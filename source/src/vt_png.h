/* 0.3: screen captures as PNG, shared by the emulator and the game menu.
   Up + Coin on the joystick saves the screen to capture/ (in /opt/vantage)
   as <name>-YYYYMMDD-HHMMSS.png.  Header-only: both programs link zlib. */
#ifndef VT_PNG_H
#define VT_PNG_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <zlib.h>

static void vt_png_be32(unsigned char *p, unsigned long v)
{
   p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16);
   p[2] = (unsigned char)(v >> 8);  p[3] = (unsigned char)v;
}

static int vt_png_chunk(FILE *f, const char *type, const unsigned char *data, unsigned long len)
{
   unsigned char hdr[8], crc[4];
   unsigned long c = crc32(0L, Z_NULL, 0);
   vt_png_be32(hdr, len);
   memcpy(hdr + 4, type, 4);
   c = crc32(c, hdr + 4, 4);
   if (len) c = crc32(c, data, (uInt)len);
   vt_png_be32(crc, c);
   return fwrite(hdr, 1, 8, f) == 8 && (!len || fwrite(data, 1, len, f) == len) && fwrite(crc, 1, 4, f) == 4;
}

/* rgb: w x h pixels, 3 bytes each (R, G, B), rows pitch bytes apart */
static int vt_write_png(const char *fn, const unsigned char *rgb, int w, int h, int pitch)
{
   static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
   unsigned char ihdr[13];
   unsigned long rawlen = (unsigned long)h * (1 + (unsigned long)w * 3), zlen = compressBound(rawlen);
   unsigned char *raw = malloc(rawlen), *z = malloc(zlen);
   FILE *f;
   int y, ok = 0;
   if (!raw || !z) { free(raw); free(z); return 0; }
   for (y = 0; y < h; y++) {                  /* filter type 0 on every row */
      raw[(unsigned long)y * (1 + w * 3)] = 0;
      memcpy(raw + (unsigned long)y * (1 + w * 3) + 1, rgb + (long)y * pitch, (size_t)w * 3);
   }
   if (compress2(z, &zlen, raw, rawlen, 6) == Z_OK && (f = fopen(fn, "wb")) != NULL) {
      vt_png_be32(ihdr, (unsigned long)w);
      vt_png_be32(ihdr + 4, (unsigned long)h);
      ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;   /* 8-bit RGB */
      ok = fwrite(sig, 1, 8, f) == 8 && vt_png_chunk(f, "IHDR", ihdr, 13) &&
           vt_png_chunk(f, "IDAT", z, zlen) && vt_png_chunk(f, "IEND", NULL, 0);
      if (fclose(f) != 0) ok = 0;
      if (!ok) remove(fn);
   }
   free(raw);
   free(z);
   return ok;
}

/* capture/<name>-YYYYMMDD-HHMMSS.png in the current folder (/opt/vantage),
   with -2, -3... when two land in the same second */
static void vt_capture_name(char *out, size_t n, const char *name)
{
   time_t t = time(NULL);
   struct tm tm;
   char stamp[32];
   int i;
   FILE *f;
   mkdir("capture", 0755);
   localtime_r(&t, &tm);
   strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm);
   snprintf(out, n, "capture/%s-%s.png", name, stamp);
   for (i = 2; i < 100 && (f = fopen(out, "rb")) != NULL; i++) {
      fclose(f);
      snprintf(out, n, "capture/%s-%s-%d.png", name, stamp, i);
   }
}
#endif
