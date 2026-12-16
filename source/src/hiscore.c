/*
 * hiscore.c - keep each game's high score table between sessions (r15)
 *
 * Uses MAME's hiscore.dat, which gives for each game the RAM areas of its
 * high score table, plus the values the first and last byte hold once the
 * game has written its default table:
 *
 *   romset:            (one or more names sharing the entries below)
 *   @:maincpu,program,<address>,<length>,<first byte>,<last byte>
 *   @delay=<seconds>   (optional: wait this long after the check passes)
 *
 * How it works, as in MAME's hiscore plugin:
 *   1. Each frame, wait until every area's first and last bytes hold their
 *      values: the game has set up its default table.
 *   2. Then copy hi/<romset>.hi (if there is one) over those areas.
 *   3. From then on, look at the areas every two seconds; when they have
 *      changed, write hi/<romset>.hi again (at most every 15 seconds while
 *      playing, and always when the game ends).  The file is written to a
 *      temporary name, flushed to the SD card and renamed, so a power cut
 *      can't leave a half-written file.  The file format is MAME's, so .hi
 *      files can be exchanged with MAME.
 *
 * A clone with no entry of its own uses its parent's, when the parent's
 * check bytes match.  Off in -headless runs (screenshots, tests) and with
 * hiscore=no in vantage.cfg.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "main.h"
#include "globals.h"
#include "vt_platform.h"

#define MAXAREAS 32

typedef struct { unsigned addr, len, first, last; } HSAREA;

int vt_hiscore = 1;                /* setting: hiscore=yes/no */
static HSAREA areas[MAXAREAS];
static int nareas;
static double hs_delay;            /* seconds */
static int state;                  /* 0 off, 1 waiting for the default table, 2 delay, 3 loaded */
static long frames, delay_until, next_look, next_write;
static unsigned char *last, *cur;
/* r36: the game's own default table (memory just before the saved one went in),
   and the table as seen at the previous two-second look */
static unsigned char *dflt, *seen;
static int put_back;              /* times the saved table was put back after the game reset */
static long next_reset_look;
static int datalen, dirty;
static char hsname[64];

extern pBYTE pBaseCode[3];
extern BYTE pacvram[2048], paccram[2048];
extern void pacvideowrite(UINT32 offset, UINT8 value, struct MemoryWriteByte *mwb);
extern void paccolwrite(UINT32 offset, UINT8 value, struct MemoryWriteByte *mwb);

/* main CPU memory as the game left it: a read handler or direct area if
   there is one; else, where a write handler covers the address, VAntAGE's
   handlers keep the value in pCode[] (WRITE_MEM), which on boards that bank
   the CPU's base (the Pac-Man family) is not the base the CPU reads; else
   the CPU's own memory */
static unsigned char hs_rd(unsigned a)
{
   struct MemoryReadByte *m = pBoard->boardIO[0].memread;
   struct MemoryWriteByte *w = pBoard->boardIO[0].memwrite;
   a &= 0xffff;
   for (; m && (m->lowAddr & 0xffff) != 0xffff; m++)
      if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff))
         return m->memoryCall ? m->memoryCall(a, m) : ((UINT8 *)m->pUserArea)[a - m->lowAddr];
   for (; w && (w->lowAddr & 0xffff) != 0xffff; w++)
      if (a >= (w->lowAddr & 0xffff) && a <= (w->highAddr & 0xffff)) {
         /* the Pac-Man boards' own video and colour RAM (what is on screen) */
         if (w->memoryCall == pacvideowrite) return pacvram[(a - w->lowAddr) & 0x7ff];
         if (w->memoryCall == paccolwrite) return paccram[(a - w->lowAddr) & 0x7ff];
         return w->memoryCall ? pCode[a] : ((UINT8 *)w->pUserArea)[a - w->lowAddr];
      }
   return pBaseCode[0][baseoffset + a];
}

static void hs_wr(unsigned a, unsigned char v)
{
   struct MemoryWriteByte *m = pBoard->boardIO[0].memwrite;
   a &= 0xffff;
   if (hs_rd(a) == v) return;       /* only real changes: restoring the default table touches nothing */
   for (; m && (m->lowAddr & 0xffff) != 0xffff; m++)
      if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff)) {
         if (m->memoryCall) m->memoryCall(a, v, m);
         else ((UINT8 *)m->pUserArea)[a - m->lowAddr] = v;
         return;
      }
   pBaseCode[0][baseoffset + a] = v;
}

/* read hiscore.dat: the entries of the group that names `want` */
static int parse(const char *want)
{
   FILE *f = fopen("hiscore.dat", "r");
   char line[512];
   int matched = 0, inentries = 0, ok = 1;
   if (!f) return 0;
   nareas = 0;
   hs_delay = 0;
   while (fgets(line, sizeof line, f)) {
      char *p = line, *e;
      while (isspace((unsigned char)*p)) p++;
      if (*p == ';' || !*p) continue;
      if (*p == '@') {                       /* an entry of the current group */
         inentries = 1;
         if (!matched) continue;
         if (!strncmp(p, "@delay=", 7)) hs_delay = atof(p + 7);
         else if (!strncmp(p, "@:maincpu,program,", 18)) {
            unsigned ad, ln, fi, la;
            if (nareas < MAXAREAS && sscanf(p + 18, "%x,%x,%x,%x", &ad, &ln, &fi, &la) == 4 && ln > 0 && ln <= 0x2000) {
               areas[nareas].addr = ad; areas[nareas].len = ln;
               areas[nareas].first = fi & 0xff; areas[nareas].last = la & 0xff;
               nareas++;
            } else ok = 0;
         } else ok = 0;                      /* another CPU or memory: not supported */
         continue;
      }
      if (inentries) {                       /* a name after entries: a new group */
         if (matched) break;
         inentries = 0;
      }
      if (!(e = strchr(p, ':'))) continue;   /* "name:" or "name,software:" */
      *e = 0;
      if ((e = strchr(p, ','))) *e = 0;
      if (!strcmp(p, want)) matched = 1;
   }
   fclose(f);
   if (!matched || !ok) nareas = 0;
   return nareas > 0;
}

static int table_ready(void)
{
   int i;
   for (i = 0; i < nareas; i++)
      if (hs_rd(areas[i].addr) != areas[i].first || hs_rd(areas[i].addr + areas[i].len - 1) != areas[i].last)
         return 0;
   return 1;
}

/* r36: a table cleared to zeros, as while a game restarts */
static int all_zero(const unsigned char *b)
{
   int i;
   for (i = 0; i < datalen; i++) if (b[i]) return 0;
   return 1;
}

static void grab(unsigned char *buf)
{
   int i, k = 0;
   unsigned j;
   for (i = 0; i < nareas; i++)
      for (j = 0; j < areas[i].len; j++) buf[k++] = hs_rd(areas[i].addr + j);
}

static void path(char *out, size_t n, const char *suffix)
{
   snprintf(out, n, "hi/%s.hi%s", hsname, suffix);
}

static void save(void)
{
   char p[128], t[128];
   int fd;
   mkdir("hi", 0755);
   path(p, sizeof p, "");
   path(t, sizeof t, ".tmp");
   fd = open(t, O_WRONLY | O_CREAT | O_TRUNC, 0644);
   if (fd < 0) return;
   if (write(fd, cur, (size_t)datalen) != datalen) { close(fd); unlink(t); return; }
   fsync(fd);                       /* on the SD card before the rename */
   close(fd);
   if (rename(t, p) != 0) { unlink(t); return; }
   fd = open("hi", O_RDONLY);
   if (fd >= 0) { fsync(fd); close(fd); }
   memcpy(last, cur, (size_t)datalen);
   dirty = 0;
}

static void load(void)
{
   char p[128];
   FILE *f;
   int i, k = 0;
   unsigned j;
   path(p, sizeof p, "");
   f = fopen(p, "rb");
   grab(dflt);                      /* r36: the game's defaults, to spot it resetting its table */
   if (f) {
      size_t n = fread(cur, 1, (size_t)datalen, f);
      fclose(f);
      if ((int)n == datalen) {
         for (i = 0; i < nareas; i++)
            for (j = 0; j < areas[i].len; j++) hs_wr(areas[i].addr + j, cur[k++]);
         printf("High scores: loaded %s\n", p);
      } else
         printf("High scores: %s has the wrong size, ignored\n", p);
   } else
      printf("High scores: table found, nothing saved yet for this game\n");
   grab(last);                      /* what is in memory now counts as saved */
}

void hiscore_init(const char *romset, const char *parent)
{
   int i;
   state = 0;
   free(last); free(cur); free(dflt); free(seen); last = cur = dflt = seen = NULL;
   put_back = 0;
   if (!vt_hiscore || !romset) return;
   if (vt_headless && !getenv("VANTAGE_HISCORE_TEST")) return;   /* test hook */
   snprintf(hsname, sizeof hsname, "%s", romset);
   if (!parse(romset) && !(parent && *parent && parse(parent))) return;
   for (datalen = 0, i = 0; i < nareas; i++) datalen += (int)areas[i].len;
   last = malloc((size_t)datalen);
   cur = malloc((size_t)datalen);
   dflt = malloc((size_t)datalen);
   seen = malloc((size_t)datalen);
   if (!last || !cur || !dflt || !seen) return;
   frames = 0;
   state = 1;
   printf("High scores: kept for this game (hi/%s.hi)\n", hsname);
}

/* once per emulated frame */
void hiscore_frame(void)
{
   if (!state) return;
   frames++;
   if (state == 1) {
      if (frames > 60L * 600) { state = 0; return; }   /* no table after 10 minutes: give up */
      if (table_ready()) {
         state = 2;
         delay_until = frames + (long)(hs_delay * 60);
      }
   }
   if (state == 2 && frames >= delay_until) {
      load();
      state = 3;
      next_look = frames + 120;
      next_write = frames;
      next_reset_look = frames + 15;
      memcpy(seen, last, (size_t)datalen);
   }
   if (state == 3 && getenv("VANTAGE_HISCORE_TRACE")) {   /* test hook: print each change of the table */
      static unsigned char *prev; static int n;
      if (!prev || n != datalen) { free(prev); prev = calloc(1, (size_t)datalen); n = datalen; }
      grab(cur);
      if (memcmp(cur, prev, (size_t)datalen)) {
         int i; printf("HSTRACE %ld ready=%d:", frames, table_ready());
         for (i = 0; i < datalen && i < 24; i++) printf(" %02x", cur[i]);
         printf("\n"); memcpy(prev, cur, (size_t)datalen);
      }
   }
   if (state == 3 && getenv("VANTAGE_HISCORE_POKE")) {   /* test hook: "frame:fileoffset:hexbytes" -
                                                            the table changes as if the player had set a score */
      static int done;
      long pf; int po, i, k; char hx[2048];
      if (!done && sscanf(getenv("VANTAGE_HISCORE_POKE"), "%ld:%d:%2047s", &pf, &po, hx) == 3 && frames >= pf) {
         done = 1;
         for (k = 0; hx[2 * k] && hx[2 * k + 1]; k++) {
            unsigned v, j; int off = po + k, base = 0;
            sscanf(hx + 2 * k, "%2x", &v);
            for (i = 0; i < nareas; i++) {
               if (off < base + (int)areas[i].len) { j = (unsigned)(off - base); hs_wr(areas[i].addr + j, (unsigned char)v); break; }
               base += (int)areas[i].len;
            }
         }
         printf("HSPOKE at frame %ld\n", frames);
      }
   }
   /* r36: some games reset themselves now and then (1943 does every ~80 s in
      attract mode), clearing RAM and writing their default table again.  The
      saved table is put back each time, instead of the defaults being saved
      over it. */
   if (state == 3 && frames >= next_reset_look) {
      next_reset_look = frames + 15;
      grab(cur);
      if (!memcmp(cur, dflt, (size_t)datalen) && memcmp(last, dflt, (size_t)datalen)) {
         int i, k = 0;
         unsigned j;
         for (i = 0; i < nareas; i++)
            for (j = 0; j < areas[i].len; j++) hs_wr(areas[i].addr + j, last[k++]);
         if (!put_back++) printf("High scores: the game reset its table - your saved scores were put back\n");
         memcpy(seen, last, (size_t)datalen);
         next_look = frames + 120;
      }
   }
   if (state == 3 && frames >= next_look) {
      next_look = frames + 120;     /* every two seconds */
      grab(cur);
      /* a change counts once it has held for a look (2 s): the moment of a
         reset, when the table is cleared, is never saved */
      /* (not table_ready(): its marks can be on-screen digits, e.g. 1943's
         HI-SCORE, which a new high score changes - r36 lost those scores) */
      if (memcmp(cur, last, (size_t)datalen) && !memcmp(cur, seen, (size_t)datalen) && !all_zero(cur)) dirty = 1;
      memcpy(seen, cur, (size_t)datalen);
      if (dirty && frames >= next_write) {
         save();
         next_write = frames + 60L * 15;   /* not more than every 15 s */
      }
   }
}

/* when the game ends */
void hiscore_exit(void)
{
   if (state != 3) return;
   grab(cur);
   /* r36: left while the game was resetting (its defaults or a cleared table
      in memory): keep the saved table as it is */
   if (all_zero(cur) || (!memcmp(cur, dflt, (size_t)datalen) && memcmp(last, dflt, (size_t)datalen))) {
      state = 0;
      return;
   }
   if (dirty || memcmp(cur, last, (size_t)datalen) || getenv("VANTAGE_HISCORE_TEST")) save();
   state = 0;
}
