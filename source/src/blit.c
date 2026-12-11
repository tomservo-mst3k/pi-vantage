/*
 * blit.c - C versions of BLIT.S (GAS, x86) for VAntAGE/Pi.
 * Character-layer renderers for the Galaxian family of boards.
 * Behaviour matches the original assembly exactly, including its 8-bit
 * wrap-around in the scroll arithmetic (verified by running both side by
 * side on random data, see test/blitcheck).
 */
#include <stdint.h>
#include "main.h"
#include "globals.h"
#include "blit.h"

extern pBYTE Gfx;
extern pBYTE FlipGfx;
extern int gfxext;
extern int jbugbank2;
extern int jbugmodchar;
extern int unimodchar;
extern int dsize;
extern int *dpage[];

static inline void copy8x8(pBYTE d, const BYTE *s)
{
   int r;
   for (r = 0; r < 8; r++) {
      d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
      d[4] = s[4]; d[5] = s[5]; d[6] = s[6]; d[7] = s[7];
      s += 8;
      d += 512;
   }
}

/* Destination for the galaxian-style layouts (gal/moon/scram/jbug/uni).
   x,y are cell coordinates, scroll is the per-column scroll byte. */
static inline pBYTE galdest(int x, int y, BYTE scroll)
{
   unsigned xp = (unsigned)x << 3, yp = (unsigned)y << 3;
   unsigned xd, yd;
   if (realorient) {
      if ((FlipScreen & 0xff) == 1) {
         xd = ((~xp) & 0xff) + 25;
         yd = (((~yp) & 0xff) + scroll) & 0xff;
         yd += 25;
      } else {
         xd = xp + 32;
         yd = ((yp - scroll) & 0xff) + 32;
      }
      return pScreen + xd + (yd << 9);
   } else {
      unsigned row, col;
      unsigned ys = (yp - scroll) & 0xff;
      if ((FlipScreen & 0xff) == 1) {
         row = ((~xp) & 0xff) + 25;
         col = ys + 39;
      } else {
         row = xp + 32;
         col = ((~ys) & 0xff) + 32;
      }
      return pScreen + col + (row << 9);
   }
}

static inline const BYTE *galsrc(int code, int col)
{
   return (((FlipScreen & 0xff) == 1) ? FlipGfx : Gfx) + (col << 16) + (code << 6);
}

/* galaxian / jumpbug / uniwars: dirty checked against pacdirty[] */
#define EXT_NONE 0
#define EXT_JBUG 1
#define EXT_UNI  2

static inline void galfamily(int ext)
{
   int x, y;
   pBYTE cm = pCharMem, am = pAttrMem;
   for (y = startchar; y != maxchar; y++) {
      for (x = 0; x < 32; x++) {
         int code = cm[(y << 5) + x];
         unsigned key = (((unsigned)am[x * 2] | ((unsigned)am[x * 2 + 1] << 8)) << 8) | (unsigned)code;
         int *pd = &pacdirty[(y << 5) + x];
         int col;
         if ((unsigned)*pd == key) continue;
         *pd = (int)key;
         if (ext == EXT_JBUG) {
            if (jbugbank2 && (code & 0xc0) == 0x80) code += jbugmodchar;
         } else if (ext == EXT_UNI) {
            code += unimodchar;
         }
         col = am[x * 2 + 1] & 7;
         copy8x8(galdest(x, y, am[x * 2]), galsrc(code, col));
      }
   }
}

void galdispchars(void)  { galfamily(EXT_NONE); }
void jbugdispchars(void) { galfamily(EXT_JBUG); }
void unidispchars(void)  { galfamily(EXT_UNI); }

/* moon cresta / scramble: blank characters skipped, no dirty tracking */
static inline void moonfamily(int useext)
{
   int x, y;
   pBYTE cm = pCharMem, am = pAttrMem;
   BYTE blank = (BYTE)blnkchar;
   for (y = 0; y < 32; y++) {
      for (x = 0; x < 32; x++) {
         int code = cm[(y << 5) + x];
         int col;
         if ((BYTE)code == blank) continue;
         if (useext && (gfxext & 4) && (code & 0xc0) == 0x80)
            code = (code & 0x3f) | (gfxext << 6);
         col = am[x * 2 + 1] & 7;
         copy8x8(galdest(x, y, am[x * 2]), galsrc(code, col));
      }
   }
}

void moondispchars(void)  { moonfamily(1); }
void scramdispchars(void) { moonfamily(0); }

/* amidar: 16 bit dirty key, rows 2..29, no scroll, marks dirty pages */
static inline void markpage(int v)
{
   int *const *pp = &dpage[0];
   while (v >= dsize) { v -= dsize; pp++; }
   **pp = 1;
}

void amddispchars(void)
{
   int x, y;
   pBYTE cm = pCharMem, am = pAttrMem;
   for (y = 2; y != 30; y++) {
      for (x = 0; x < 32; x++) {
         int code = cm[(y << 5) + x];
         int col = am[x * 2 + 1] & 7;
         uint16_t key = (uint16_t)((col << 8) | (code & 0xff));
         uint16_t *pd;
         const BYTE *src;
         int xp, yp;
         pBYTE d;

         if (realorient)
            pd = (uint16_t *)&pacdirty[(y << 5) + x];
         else
            pd = (uint16_t *)&pacdirty[(x << 5) + ((~y) & 31)];
         if (*pd == key) continue;
         *pd = key;

         xp = x << 3;
         yp = y << 3;
         src = (((FlipScreen & 0xff) == 1) ? FlipGfx : Gfx) + (col << 16) + (code << 6);
         if (realorient) {
            if ((FlipScreen & 0xff) == 1) {
               xp = ((~xp) & 0xff) - 7;
               yp = ((~yp) & 0xff) - 4;
            }
            d = pScreen + (xp + 32) + ((yp + 32) << 9);
            if (yp >= dyoff) markpage(yp - dyoff);
            if (yp + 7 >= dyoff) markpage(yp + 7 - dyoff);
         } else {
            if ((FlipScreen & 0xff) == 1) {
               xp = ((~xp) & 0xff) - 7;
               yp = yp + 4;
            } else {
               yp = (~yp) & 0xff;
            }
            d = pScreen + (yp + 32) + ((xp + 32) << 9);
            markpage(xp);
         }
         copy8x8(d, src);
      }
   }
}

/* declared in blit.h but never implemented in the original source */
void dkdispchars(void) { }
