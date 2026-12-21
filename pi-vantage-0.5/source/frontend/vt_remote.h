/* vt_remote.h - 0.4.5: remote access over HTTPS.

   While the menu's "Remote access" screen is open, a small HTTPS server answers on the local network (port 8443):
     - a PIN (shown on the Pi's screen) is needed for everything; it opens a session cookie. Five wrong PINs shut the
       login until the screen is closed and opened again
     - only computers on the local network get an answer (private, link-local and loopback addresses)
     - screen captures: list, view, download, delete (capture/)
     - ROM zips: list, download, upload, delete (the ROM folder)
     - sample sets (zips) for games that need them: the same, in the samples folder (sub-folders are listed, not changed)
     - settings backups (.tar.gz): list, download, upload, delete (backups/); restoring one stays a menu job on the Pi
     - logs (logs/): list, view in the browser, download and delete (no upload)
     - the GPIO location setup page (gpio-config.html) and gpio.cfg
   The certificate is made once on the Pi (self-signed, web-cert.pem / web-key.pem): a browser warns about it the first
   time; its fingerprint is shown on the Pi's screen so it can be checked.
   The server runs in its own thread, so the menu keeps working while a file goes over.
   Nothing here is served when the screen is closed. */
#ifndef VT_REMOTE_H
#define VT_REMOTE_H

#include <pthread.h>
#include <sys/statvfs.h>
#include <sys/select.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/x509.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/pem.h>
#include <openssl/crypto.h>

#define RW_PORT_FIRST 8443
#define RW_PORT_LAST  8452
#define RW_MAX_UP     (256L * 1024 * 1024)      /* the biggest ROM zip taken */
#define RW_MAX_FILES  3000

typedef struct { int fd; SSL *ssl; } RConn;

/* supplied by the menu */
static int  rw_gpio_post(const char *body, size_t n, const char **msg);   /* saves a gpio.cfg: returns an HTTP status */
static void rw_log(const char *what, const char *name);

static int rw_fd = -1;
static SSL_CTX *rw_ctx;
static pthread_t rw_th;
static volatile int rw_run;
static char rw_pin[8];
static volatile int rw_fails;
static char rw_tok[4][33];
static int rw_ntok;
static volatile int rw_changed;                 /* ROMs were added or removed */
static char rw_fp[40];                          /* first bytes of the certificate's SHA-256, for checking the browser warning */
static const char *rw_romdir = "roms";
static const char *rw_sampdir = "sounds";

/* ---------- certificate ---------- */
static int rw_makecert(void)
{
   EVP_PKEY_CTX *kc = EVP_PKEY_CTX_new_id(EVP_PKEY_EC, NULL);
   EVP_PKEY *pk = NULL;
   X509 *x = NULL;
   X509_NAME *nm;
   FILE *f;
   int ok = 0, fd;
   unsigned char ser[8];
   if (!kc || EVP_PKEY_keygen_init(kc) <= 0 || EVP_PKEY_CTX_set_ec_paramgen_curve_nid(kc, NID_X9_62_prime256v1) <= 0 || EVP_PKEY_keygen(kc, &pk) <= 0) goto out;
   if (!(x = X509_new())) goto out;
   X509_set_version(x, 2);
   RAND_bytes(ser, sizeof ser); ser[0] &= 0x7f;
   { BIGNUM *bn = BN_bin2bn(ser, sizeof ser, NULL); if (bn) { BN_to_ASN1_INTEGER(bn, X509_get_serialNumber(x)); BN_free(bn); } }
   X509_time_adj_ex(X509_getm_notBefore(x), -7300, 0, NULL);       /* the Pi has no clock of its own: start far back, end far on */
   X509_time_adj_ex(X509_getm_notAfter(x), 21900, 0, NULL);
   X509_set_pubkey(x, pk);
   nm = X509_get_subject_name(x);
   X509_NAME_add_entry_by_txt(nm, "CN", MBSTRING_ASC, (const unsigned char *)"pi-vantage", -1, -1, 0);
   X509_set_issuer_name(x, nm);
   if (!X509_sign(x, pk, EVP_sha256())) goto out;
   if ((fd = open("web-key.pem", O_WRONLY | O_CREAT | O_TRUNC, 0600)) < 0) goto out;
   if (!(f = fdopen(fd, "w"))) { close(fd); goto out; }
   if (!PEM_write_PrivateKey(f, pk, NULL, NULL, 0, NULL, NULL)) { fclose(f); goto out; }
   if (fclose(f) != 0) goto out;
   if (!(f = fopen("web-cert.pem", "w"))) goto out;
   if (!PEM_write_X509(f, x)) { fclose(f); goto out; }
   if (fclose(f) != 0) goto out;
   ok = 1;
out:
   if (x) X509_free(x);
   if (pk) EVP_PKEY_free(pk);
   if (kc) EVP_PKEY_CTX_free(kc);
   return ok;
}

static int rw_ctx_open(void)
{
   X509 *x;
   unsigned char md[32];
   unsigned int ml = 0;
   int i;
   if (access("web-cert.pem", R_OK) != 0 || access("web-key.pem", R_OK) != 0) { if (!rw_makecert()) return 0; }
   if (!(rw_ctx = SSL_CTX_new(TLS_server_method()))) return 0;
   SSL_CTX_set_min_proto_version(rw_ctx, TLS1_2_VERSION);
   SSL_CTX_set_options(rw_ctx, SSL_OP_NO_COMPRESSION | SSL_OP_CIPHER_SERVER_PREFERENCE);
   SSL_CTX_set_ciphersuites(rw_ctx, "TLS_CHACHA20_POLY1305_SHA256:TLS_AES_128_GCM_SHA256");   /* ChaCha first: quicker on a Pi Zero (no AES hardware) */
   SSL_CTX_set_cipher_list(rw_ctx, "ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-ECDSA-AES128-GCM-SHA256");
   if (SSL_CTX_use_certificate_file(rw_ctx, "web-cert.pem", SSL_FILETYPE_PEM) != 1 ||
       SSL_CTX_use_PrivateKey_file(rw_ctx, "web-key.pem", SSL_FILETYPE_PEM) != 1 || SSL_CTX_check_private_key(rw_ctx) != 1) {
      /* an unreadable or mismatched pair: make a fresh one once */
      SSL_CTX_free(rw_ctx); rw_ctx = NULL;
      if (!rw_makecert() || !(rw_ctx = SSL_CTX_new(TLS_server_method()))) return 0;
      SSL_CTX_set_min_proto_version(rw_ctx, TLS1_2_VERSION);
      SSL_CTX_set_ciphersuites(rw_ctx, "TLS_CHACHA20_POLY1305_SHA256:TLS_AES_128_GCM_SHA256");
      SSL_CTX_set_cipher_list(rw_ctx, "ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-ECDSA-AES128-GCM-SHA256");
      if (SSL_CTX_use_certificate_file(rw_ctx, "web-cert.pem", SSL_FILETYPE_PEM) != 1 ||
          SSL_CTX_use_PrivateKey_file(rw_ctx, "web-key.pem", SSL_FILETYPE_PEM) != 1) { SSL_CTX_free(rw_ctx); rw_ctx = NULL; return 0; }
   }
   rw_fp[0] = 0;
   if ((x = SSL_CTX_get0_certificate(rw_ctx)) != NULL && X509_digest(x, EVP_sha256(), md, &ml) == 1)
      for (i = 0; i < 8 && i < (int)ml; i++) snprintf(rw_fp + i * 3, sizeof rw_fp - (size_t)i * 3, "%02X%s", md[i], i < 7 ? ":" : "");
   return 1;
}

/* ---------- small helpers ---------- */
static int rw_private(const struct sockaddr_in *a)
{
   unsigned long ip = ntohl(a->sin_addr.s_addr);
   return (ip >> 24) == 10 || (ip >> 24) == 127 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8 || (ip >> 16) == 0xA9FE;
}

static int rw_write(RConn *c, const void *b, size_t n)
{
   const char *p = b;
   while (n) {
      int w = SSL_write(c->ssl, p, n > 16384 ? 16384 : (int)n);
      if (w <= 0) return 0;
      p += w; n -= (size_t)w;
   }
   return 1;
}

static void rw_head(RConn *c, const char *status, const char *type, long len, const char *extra)
{
   char h[700];
   int n = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\nCache-Control: no-store\r\n"
                    "X-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\n%s\r\n",
                    status, type, len, extra ? extra : "");
   rw_write(c, h, (size_t)n);
}

static void rw_reply(RConn *c, const char *status, const char *type, const char *body, size_t len, const char *extra)
{
   rw_head(c, status, type, (long)len, extra);
   if (len) rw_write(c, body, len);
}

static void rw_text(RConn *c, const char *status, const char *msg) { rw_reply(c, status, "text/plain; charset=utf-8", msg, strlen(msg), NULL); }

static const char RW_CSP[] = "Content-Security-Policy: default-src 'self'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-inline'; frame-ancestors 'none'\r\n";

static const char *rw_hdr(const char *h, const char *name, char *out, size_t n)    /* a request header's value (case-insensitive), or NULL */
{
   size_t nl = strlen(name);
   const char *p = h;
   while ((p = strchr(p, '\n')) != NULL) {
      p++;
      if (!strncasecmp(p, name, nl) && p[nl] == ':') {
         const char *v = p + nl + 1;
         size_t i = 0;
         while (*v == ' ' || *v == '\t') v++;
         while (*v && *v != '\r' && *v != '\n' && i < n - 1) out[i++] = *v++;
         out[i] = 0;
         return out;
      }
   }
   return NULL;
}

static int rw_qparam(const char *q, const char *key, char *out, size_t n)       /* ?a=1&b=2, with %XX decoded */
{
   size_t kl = strlen(key);
   while (q && *q) {
      if (!strncmp(q, key, kl) && q[kl] == '=') {
         const char *v = q + kl + 1;
         size_t i = 0;
         while (*v && *v != '&' && i < n - 1) {
            if (*v == '%' && isxdigit((unsigned char)v[1]) && isxdigit((unsigned char)v[2])) {
               char hx[3] = { v[1], v[2], 0 };
               out[i++] = (char)strtol(hx, NULL, 16); v += 3;
            } else out[i++] = *v++;
         }
         out[i] = 0;
         return 1;
      }
      q = strchr(q, '&');
      if (q) q++;
   }
   return 0;
}

static void rw_unpct(const char *v, char *out, size_t n)        /* %XX decoded */
{
   size_t i = 0;
   while (*v && i < n - 1) {
      if (*v == '%' && isxdigit((unsigned char)v[1]) && isxdigit((unsigned char)v[2])) { char hx[3] = { v[1], v[2], 0 }; out[i++] = (char)strtol(hx, NULL, 16); v += 3; }
      else out[i++] = *v++;
   }
   out[i] = 0;
}

static int rw_name_ok(const char *s)
{
   size_t l = strlen(s), i;
   if (l < 1 || l > 100 || s[0] == '.' || strstr(s, "..")) return 0;
   for (i = 0; i < l; i++) {
      unsigned char ch = (unsigned char)s[i];
      if (!(isalnum(ch) || ch == '.' || ch == '_' || ch == '-' || ch == ' ' || ch == '(' || ch == ')')) return 0;
   }
   return 1;
}

static int rw_has_ext(const char *s, const char *ext)
{
   size_t l = strlen(s), e = strlen(ext);
   return l > e && !strcasecmp(s + l - e, ext);
}

/* the folder for ?d=capture, roms, sounds or backups, or NULL */
static const char *rw_dir(const char *d)
{
   if (!strcmp(d, "capture")) return "capture";
   if (!strcmp(d, "roms")) return rw_romdir;
   if (!strcmp(d, "sounds")) return rw_sampdir;
   if (!strcmp(d, "backups")) return "backups";
   if (!strcmp(d, "logs")) return "logs";            /* 0.4.6.6: read, download and clear only */
   return NULL;
}

static int rw_file_ok(const char *d, const char *name)
{
   if (!rw_name_ok(name)) return 0;
   if (!strcmp(d, "roms") || !strcmp(d, "sounds")) return rw_has_ext(name, ".zip");
   if (!strcmp(d, "backups")) return rw_has_ext(name, ".tar.gz");
   if (!strcmp(d, "logs")) return rw_has_ext(name, ".log") || rw_has_ext(name, ".old") || rw_has_ext(name, ".txt");
   return 1;
}

/* what may be uploaded to a folder: the leading bytes every such file has */
static int rw_up_magic(const char *d, const unsigned char *b, int n)
{
   if (!strcmp(d, "roms") || !strcmp(d, "sounds")) return n >= 4 && !memcmp(b, "PK\3\4", 4);
   if (!strcmp(d, "backups")) return n >= 3 && b[0] == 0x1f && b[1] == 0x8b;
   return 0;
}

static const char *rw_ctype(const char *n, int *inl)
{
   *inl = 1;
   if (rw_has_ext(n, ".log") || rw_has_ext(n, ".old") || rw_has_ext(n, ".txt")) return "text/plain; charset=utf-8";   /* logs show in the browser */
   if (rw_has_ext(n, ".png")) return "image/png";
   if (rw_has_ext(n, ".jpg") || rw_has_ext(n, ".jpeg")) return "image/jpeg";
   *inl = 0;
   if (rw_has_ext(n, ".zip")) return "application/zip";
   if (rw_has_ext(n, ".tar.gz")) return "application/gzip";
   return "application/octet-stream";
}

/* ---------- login ---------- */
static int rw_authed(const char *hdrs)
{
   char ck[400];
   const char *p;
   int i;
   if (!rw_hdr(hdrs, "Cookie", ck, sizeof ck)) return 0;
   for (p = ck; (p = strstr(p, "vt=")) != NULL; p += 3) {
      if (p != ck && p[-1] != ' ' && p[-1] != ';') continue;
      for (i = 0; i < rw_ntok; i++) if (CRYPTO_memcmp(p + 3, rw_tok[i], 32) == 0) return 1;
   }
   return 0;
}

static const char RW_LOGIN[] =
"<!doctype html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
"<title>pi-VAntAGE</title><style>body{font-family:sans-serif;background:#0c1226;color:#e6edf3;text-align:center;padding:3em 1em}"
"input,button{font-size:1.4em;padding:.4em .6em;border-radius:6px;border:1px solid #3a5bd8;background:#161b22;color:#e6edf3}"
"button{background:#3a5bd8;cursor:pointer}h1{color:#f6c445}#m{color:#f0b429;height:1.5em}</style></head><body>"
"<h1>pi-VAntAGE remote access</h1><p>Type the PIN shown on the Pi's screen.</p>"
"<form id=\"f\"><input id=\"p\" type=\"password\" inputmode=\"numeric\" autocomplete=\"off\" maxlength=\"6\" autofocus> <button>Open</button></form>"
"<p id=\"m\"></p><script>document.getElementById('f').onsubmit=function(e){e.preventDefault();"
"fetch('/api/login',{method:'POST',headers:{'X-VT':'1'},body:'pin='+encodeURIComponent(document.getElementById('p').value)})"
".then(function(r){return r.text().then(function(t){if(r.ok)location.reload();else document.getElementById('m').textContent=t;});})"
".catch(function(){document.getElementById('m').textContent='Could not reach the Pi';});};</script></body></html>";

static void rw_login(RConn *c, const char *body, size_t n)
{
   char pin[16] = "";
   unsigned char r[16];
   char *tok;
   int i;
   if (rw_fails >= 5) { rw_text(c, "403 Forbidden", "Too many wrong PINs: close the Remote access screen on the Pi and open it again"); return; }
   if (n > 5 && !strncmp(body, "pin=", 4)) { size_t l = n - 4; if (l >= sizeof pin) l = sizeof pin - 1; memcpy(pin, body + 4, l); pin[l] = 0; }
   if (strlen(pin) != strlen(rw_pin) || CRYPTO_memcmp(pin, rw_pin, strlen(rw_pin)) != 0) {
      rw_fails++;
      usleep(1000000);                                   /* slows a guesser down */
      rw_text(c, "403 Forbidden", rw_fails >= 5 ? "Wrong PIN. Login is now shut: close and reopen Remote access on the Pi" : "Wrong PIN: use the one on the Pi's screen");
      rw_log("wrong PIN", "");
      return;
   }
   rw_fails = 0;
   RAND_bytes(r, sizeof r);
   if (rw_ntok < 4) rw_ntok++;
   for (i = rw_ntok - 1; i > 0; i--) memcpy(rw_tok[i], rw_tok[i - 1], 33);           /* newest first, four kept */
   tok = rw_tok[0];
   for (i = 0; i < 16; i++) snprintf(tok + i * 2, 3, "%02x", r[i]);
   {
      char ex[160];
      snprintf(ex, sizeof ex, "Set-Cookie: vt=%s; Path=/; Secure; HttpOnly; SameSite=Strict\r\n", tok);
      rw_head(c, "200 OK", "text/plain", 2, ex);
      rw_write(c, "ok", 2);
   }
   rw_log("login", "");
}

/* ---------- files ---------- */
typedef struct { char n[104]; long s; long t; } RFile;
static int rw_cmp(const void *a, const void *b) { return strcasecmp(((const RFile *)a)->n, ((const RFile *)b)->n); }

static void rw_list(RConn *c, const char *d)
{
   const char *dir = rw_dir(d);
   DIR *dp;
   struct dirent *de;
   RFile *fl;
   int n = 0, i;
   char *js;
   size_t cap, len = 0;
   struct statvfs sv;
   if (!dir) { rw_text(c, "400 Bad Request", "unknown folder"); return; }
   fl = malloc(sizeof *fl * RW_MAX_FILES);
   if (!fl) { rw_text(c, "500 Internal Server Error", "out of memory"); return; }
   if ((dp = opendir(dir)) != NULL) {
      while ((de = readdir(dp)) != NULL && n < RW_MAX_FILES) {
         struct stat st;
         char p[700];
         int isdir;
         if (!rw_name_ok(de->d_name)) continue;
         snprintf(p, sizeof p, "%s/%s", dir, de->d_name);
         if (stat(p, &st) != 0) continue;
         isdir = S_ISDIR(st.st_mode) && !strcmp(d, "sounds");                 /* unzipped sample sets show, read-only */
         if (!isdir && !(S_ISREG(st.st_mode) && rw_file_ok(d, de->d_name))) continue;
         snprintf(fl[n].n, sizeof fl[n].n, "%s", de->d_name); fl[n].s = isdir ? -1 : (long)st.st_size; fl[n].t = (long)st.st_mtime; n++;
      }
      closedir(dp);
   }
   qsort(fl, (size_t)n, sizeof *fl, rw_cmp);
   cap = 200 + (size_t)n * 160;
   if (!(js = malloc(cap))) { free(fl); rw_text(c, "500 Internal Server Error", "out of memory"); return; }
   len = (size_t)snprintf(js, cap, "{\"free\":%lld,\"files\":[", (statvfs(dir, &sv) == 0) ? (long long)sv.f_bavail * (long long)sv.f_frsize : -1LL);
   for (i = 0; i < n; i++) len += (size_t)snprintf(js + len, cap - len, "%s{\"n\":\"%s\",\"s\":%ld,\"t\":%ld}", i ? "," : "", fl[i].n, fl[i].s, fl[i].t);
   len += (size_t)snprintf(js + len, cap - len, "]}");
   rw_reply(c, "200 OK", "application/json", js, len, NULL);
   free(js); free(fl);
}

static void rw_download(RConn *c, const char *d, const char *name)
{
   const char *dir = rw_dir(d);
   char p[700], ex[240], buf[16384];
   int inl;
   const char *ct;
   struct stat st;
   FILE *f;
   size_t r;
   if (!dir || !rw_file_ok(d, name)) { rw_text(c, "404 Not Found", "not found"); return; }
   snprintf(p, sizeof p, "%s/%s", dir, name);
   if (stat(p, &st) != 0 || !S_ISREG(st.st_mode) || !(f = fopen(p, "rb"))) { rw_text(c, "404 Not Found", "not found"); return; }
   ct = rw_ctype(name, &inl);
   snprintf(ex, sizeof ex, "Content-Disposition: %s; filename=\"%s\"\r\n", inl ? "inline" : "attachment", name);
   rw_head(c, "200 OK", ct, (long)st.st_size, ex);
   while ((r = fread(buf, 1, sizeof buf, f)) > 0) if (!rw_write(c, buf, r)) break;
   fclose(f);
   rw_log("sent", name);
}

static void rw_delete(RConn *c, const char *d, const char *name)
{
   const char *dir = rw_dir(d);
   char p[700];
   if (!dir || !rw_file_ok(d, name)) { rw_text(c, "400 Bad Request", "that name can't be used"); return; }
   snprintf(p, sizeof p, "%s/%s", dir, name);
   if (unlink(p) != 0) { rw_text(c, "404 Not Found", "no such file"); return; }
   if (!strcmp(d, "roms")) rw_changed = 1;
   rw_log("deleted", name);
   rw_text(c, "200 OK", "deleted");
}

/* a raw upload: the body is the file.  ROM zips only; kept under a temporary name until it has all arrived and looks like a zip */
static void rw_upload(RConn *c, const char *d, const char *name, long clen, const char *pre, size_t npre)
{
   const char *dir = rw_dir(d);
   char tmp[700], fin[700], buf[16384];
   struct statvfs sv;
   FILE *f;
   long left = clen;
   int first = 1, bad = 0;
   if (!dir || !strcmp(d, "capture") || !strcmp(d, "logs") || !rw_file_ok(d, name)) { rw_text(c, "400 Bad Request", "that file type can't be added here, or the name can't be used"); return; }
   if (clen <= 0 || clen > RW_MAX_UP) { rw_text(c, "413 Payload Too Large", "that file is too big (256 MB at most)"); return; }
   if (statvfs(dir, &sv) == 0 && (long long)sv.f_bavail * (long long)sv.f_frsize < (long long)clen + 64LL * 1024 * 1024) { rw_text(c, "507 Insufficient Storage", "not enough room on the Pi"); return; }
   mkdir(dir, 0755);                                      /* backups/ may not exist yet */
   snprintf(tmp, sizeof tmp, "%s/.upload.tmp", dir);
   snprintf(fin, sizeof fin, "%s/%s", dir, name);
   if (!(f = fopen(tmp, "wb"))) { rw_text(c, "500 Internal Server Error", "couldn't write in the ROM folder"); return; }
   while (left > 0) {
      int r;
      size_t take;
      if (npre) { take = npre > (size_t)left ? (size_t)left : npre; memcpy(buf, pre, take); pre += take; npre -= take; r = (int)take; }
      else { r = SSL_read(c->ssl, buf, left > (long)sizeof buf ? (int)sizeof buf : (int)left); if (r <= 0) { bad = 2; break; } }
      if (first) { if (!rw_up_magic(d, (const unsigned char *)buf, r)) { bad = 1; break; } first = 0; }
      if (fwrite(buf, 1, (size_t)r, f) != (size_t)r) { bad = 3; break; }
      left -= r;
   }
   if (fclose(f) != 0 && !bad) bad = 3;
   if (bad) {
      unlink(tmp);
      if (bad == 1) rw_text(c, "400 Bad Request", "that isn't the right kind of file");
      else if (bad == 3) rw_text(c, "507 Insufficient Storage", "couldn't write the file (disk full?)");
      return;                                          /* a broken connection gets no reply */
   }
   if (rename(tmp, fin) != 0) { unlink(tmp); rw_text(c, "500 Internal Server Error", "couldn't save the file"); return; }
   rw_changed = 1;
   rw_log("received", name);
   rw_text(c, "200 OK", "saved");
}

/* ---------- one request ---------- */
static void rw_serve(RConn *c)
{
   char req[8200], tmp[300], d[40], nm[160];
   size_t got = 0, hlen = 0, i;
   char *he, *path, *q, *sp, *meth;
   long clen = 0;
   int post, auth;
   while (got < sizeof req - 1) {
      int r = SSL_read(c->ssl, req + got, (int)(sizeof req - 1 - got));
      if (r <= 0) return;
      got += (size_t)r; req[got] = 0;
      if ((he = strstr(req, "\r\n\r\n")) != NULL) { hlen = (size_t)(he - req) + 4; break; }
   }
   if (!hlen) { rw_text(c, "431 Request Header Fields Too Large", "too big"); return; }
   req[hlen - 2] = 0;                                    /* the headers end here */
   meth = req;
   post = !strncmp(req, "POST ", 5);
   if (!post && strncmp(req, "GET ", 4)) { rw_text(c, "405 Method Not Allowed", "no"); return; }
   path = req + (post ? 5 : 4);
   if ((sp = strchr(path, ' ')) != NULL) *sp = 0; else { rw_text(c, "400 Bad Request", "bad request"); return; }
   (void)meth;
   if ((q = strchr(path, '?')) != NULL) *q++ = 0;
   if (rw_hdr(sp + 1, "Content-Length", tmp, sizeof tmp)) clen = atol(tmp);
   auth = rw_authed(sp + 1);
   if (post && !rw_hdr(sp + 1, "X-VT", tmp, sizeof tmp)) { rw_text(c, "403 Forbidden", "missing header"); return; }   /* a page on another site can't send this */
   {
      const char *body = req + hlen;
      size_t have = got > hlen ? got - hlen : 0;
      if (post && !strcmp(path, "/api/login")) {
         char b[40];
         size_t l = have < sizeof b - 1 ? have : sizeof b - 1;
         memcpy(b, body, l); b[l] = 0;
         for (i = l; i < (size_t)clen && i < sizeof b - 1; i++) {      /* the rest of a short body */
            if (SSL_read(c->ssl, b + i, 1) <= 0) break;
            l = i + 1; b[l] = 0;
         }
         rw_login(c, b, l);
         return;
      }
      if (!auth) {
         if (!post && !strcmp(path, "/")) rw_reply(c, "200 OK", "text/html; charset=utf-8", RW_LOGIN, sizeof RW_LOGIN - 1, RW_CSP);
         else rw_text(c, "401 Unauthorized", "log in first");
         return;
      }
      if (!post) {
         if (!strcmp(path, "/") || !strcmp(path, "/gpio")) {
            FILE *f = fopen(!strcmp(path, "/") ? "remote.html" : "gpio-config.html", "rb");
            char *b;
            long n;
            if (!f) { rw_text(c, "404 Not Found", "the page is missing - run install.sh again"); return; }
            fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
            if (n < 0 || n > 400000 || !(b = malloc((size_t)n + 1))) { fclose(f); rw_text(c, "500 Internal Server Error", "page too big"); return; }
            n = (long)fread(b, 1, (size_t)n, f); fclose(f);
            rw_reply(c, "200 OK", "text/html; charset=utf-8", b, (size_t)n, RW_CSP);
            free(b);
         } else if (!strcmp(path, "/gpio.cfg")) {
            FILE *f = fopen("gpio.cfg", "rb");
            char b[8000];
            size_t n;
            if (!f) { rw_text(c, "404 Not Found", "no gpio.cfg yet"); return; }
            n = fread(b, 1, sizeof b, f); fclose(f);
            rw_reply(c, "200 OK", "text/plain; charset=utf-8", b, n, NULL);
         } else if (!strcmp(path, "/api/list")) {
            if (q && rw_qparam(q, "d", d, sizeof d)) rw_list(c, d); else rw_text(c, "400 Bad Request", "which folder?");
         } else if (!strncmp(path, "/dl/", 4)) {
            char *sl = strchr(path + 4, '/');
            if (!sl) { rw_text(c, "404 Not Found", "not found"); return; }
            *sl = 0;
            {
               char dec[160];
               rw_unpct(sl + 1, dec, sizeof dec);
               rw_download(c, path + 4, dec);
            }
         } else rw_text(c, "404 Not Found", "not found");
         return;
      }
      /* POST, logged in */
      if (!strcmp(path, "/api/rm")) {
         if (q && rw_qparam(q, "d", d, sizeof d) && rw_qparam(q, "n", nm, sizeof nm)) rw_delete(c, d, nm); else rw_text(c, "400 Bad Request", "which file?");
      } else if (!strcmp(path, "/api/up")) {
         if (q && rw_qparam(q, "d", d, sizeof d) && rw_qparam(q, "n", nm, sizeof nm)) rw_upload(c, d, nm, clen, body, have); else rw_text(c, "400 Bad Request", "which file?");
      } else if (!strcmp(path, "/gpio.cfg")) {
         const char *msg = "";
         int st;
         if (clen <= 0 || clen > 6000) { rw_text(c, "400 Bad Request", "bad request"); return; }
         {
            static char gb[6100];
            size_t l = have < (size_t)clen ? have : (size_t)clen;
            memcpy(gb, body, l);
            while (l < (size_t)clen) { int r = SSL_read(c->ssl, gb + l, (int)((size_t)clen - l)); if (r <= 0) return; l += (size_t)r; }
            gb[l] = 0;
            st = rw_gpio_post(gb, l, &msg);
         }
         rw_text(c, st == 200 ? "200 OK" : st == 400 ? "400 Bad Request" : "500 Internal Server Error", msg);
      } else rw_text(c, "404 Not Found", "not found");
   }
}

static void *rw_thread(void *arg)
{
   (void)arg;
   while (rw_run) {
      fd_set fs;
      struct timeval tv = { 0, 200000 };
      struct sockaddr_in pa;
      socklen_t pl = sizeof pa;
      int cfd;
      RConn c;
      FD_ZERO(&fs); FD_SET(rw_fd, &fs);
      if (select(rw_fd + 1, &fs, NULL, NULL, &tv) <= 0) continue;
      if ((cfd = accept(rw_fd, (struct sockaddr *)&pa, &pl)) < 0) continue;
      if (pa.sin_family != AF_INET || !rw_private(&pa)) { close(cfd); continue; }      /* the local network only */
      {
         struct timeval to = { 15, 0 };
         setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &to, sizeof to);
         setsockopt(cfd, SOL_SOCKET, SO_SNDTIMEO, &to, sizeof to);
      }
      c.fd = cfd;
      if ((c.ssl = SSL_new(rw_ctx)) == NULL) { close(cfd); continue; }
      SSL_set_fd(c.ssl, cfd);
      if (SSL_accept(c.ssl) == 1) { rw_serve(&c); SSL_shutdown(c.ssl); }
      SSL_free(c.ssl);
      close(cfd);
   }
   return NULL;
}

static int rw_start(int *port, const char *romdir, const char *sampdir)
{
   int p, fd;
   unsigned char r[4];
   unsigned v = 0, i;
   signal(SIGPIPE, SIG_IGN);
   rw_romdir = romdir; rw_sampdir = sampdir;
   if (!rw_ctx && !rw_ctx_open()) return 0;
   for (p = RW_PORT_FIRST; p <= RW_PORT_LAST; p++) {
      struct sockaddr_in a;
      int one = 1;
      if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) return 0;
      setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
      memset(&a, 0, sizeof a);
      a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons((unsigned short)p);
      if (bind(fd, (struct sockaddr *)&a, sizeof a) == 0 && listen(fd, 4) == 0) { rw_fd = fd; *port = p; break; }
      close(fd);
   }
   if (rw_fd < 0) return 0;
   if (RAND_bytes(r, sizeof r) != 1) memset(r, 0x55, sizeof r);
   for (i = 0; i < 4; i++) v = v << 8 | r[i];
   snprintf(rw_pin, sizeof rw_pin, "%06u", v % 1000000u);
   rw_fails = 0; rw_ntok = 0; rw_changed = 0;
   memset(rw_tok, 0, sizeof rw_tok);
   rw_run = 1;
   if (pthread_create(&rw_th, NULL, rw_thread, NULL) != 0) { rw_run = 0; close(rw_fd); rw_fd = -1; return 0; }
   return 1;
}

static void rw_stop(void)
{
   if (rw_fd < 0) return;
   rw_run = 0;
   pthread_join(rw_th, NULL);
   close(rw_fd); rw_fd = -1;
   memset(rw_tok, 0, sizeof rw_tok); rw_ntok = 0;      /* every login ends with the screen */
}

#endif
