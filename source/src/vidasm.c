/*
 * vidasm.c - C versions of VIDASM.ASM (NASM, x86) for VAntAGE/Pi.
 * Behaviour matches the original assembly exactly (verified by running both
 * side by side on random data, see test/blitcheck).
 *
 * Screen buffer: 8-bit, 512 bytes per line, 32 pixel border on the
 * left/top (x,y passed in are game coordinates, +32 applied here).
 */
#include <stdint.h>
#include <string.h>
#include "main.h"
#include "globals.h"
#include "video.h"

extern int dirtyups;
extern pBYTE Sprites;
extern pBYTE Gfx;
extern pBYTE FlipGfx;
extern int transcol;
void markgendirty(int x, int y);

void fastcopy(pBYTE pDest, pBYTE pSrc, int len)
{
   /* len is a count of 32-bit words (rep movsd) */
   memmove(pDest, pSrc, (size_t)len * 4);
}

/* walk a 16x16 sprite, with the original's flip handling */
#define SPR_SETUP()                                                     \
   int xmove = 1, ymove = 0x1f0;                                        \
   pBYTE d = pScreen + x + (y << 9);                                    \
   if (flipy) { d += 0x1e00; ymove = -0x210; }                          \
   if (flipx) { d += 0x0f; xmove = -1; ymove += 0x20; }

void sprblit(int x, int y, int value, int col, int flipx, int flipy)
{
   pBYTE s;
   int r, c;
   BYTE t = (BYTE)transcol;

   x += 32;
   if (x <= 0) return;
   y += 32;
   if (y <= 0) return;
   if (dirtyups)
      markgendirty(x, y);
   s = Sprites + (value << 8) + (col << 17);
   {
      SPR_SETUP();
      for (r = 0; r < 16; r++) {
         for (c = 0; c < 16; c++) {
            BYTE v = *s++;
            if (v != t) *d = v;
            d += xmove;
         }
         d += ymove;
      }
   }
}

void sprblitlk(int x, int y, int value, int col, int flipx, int flipy, int lkup, int colshift, int behind)
{
   pBYTE s, lk;
   int r, c, precol;

   x += 32;
   if (x <= 0) return;
   y += 32;
   if (y <= 0) return;
   precol = col << colshift;
   lk = collookups[0] + (lkup << 10);
   s = Sprites + (value << 8);
   {
      SPR_SETUP();
      if (behind) {
         for (r = 0; r < 16; r++) {
            for (c = 0; c < 16; c++) {
               if (*d == 0) {
                  BYTE v = lk[*s | precol];
                  if (v) *d = v;
               }
               d += xmove;
               s++;
            }
            d += ymove;
         }
      } else {
         for (r = 0; r < 16; r++) {
            for (c = 0; c < 16; c++) {
               BYTE v = lk[*s++ | precol];
               if (v) *d = v;
               d += xmove;
            }
            d += ymove;
         }
      }
   }
}

static inline pBYTE charsrc(int value)
{
   return (FlipScreen ? FlipGfx : Gfx) + (value << 6);
}

void charblitlk(int x, int y, int value, int col, int lkup, int colshift)
{
   pBYTE s, d, lk;
   int r, c, precol;

   x += 32;
   if (x <= 0) return;
   y += 32;
   if (y <= 0) return;
   precol = col << colshift;
   lk = collookups[0] + (lkup << 10);
   s = charsrc(value);
   d = pScreen + (y << 9) + x;
   for (r = 0; r < 8; r++) {
      for (c = 0; c < 8; c++)
         d[c] = lk[*s++ | precol];
      d += 512;
   }
}

void charblitlktmp(pBYTE pDest, int x, int y, int value, int col, int lkup, int colshift)
{
   pBYTE s, d, lk;
   int r, c, precol;

   if (x < 0) return;
   if (y < 0) return;
   precol = col << colshift;
   lk = collookups[0] + (lkup << 10);
   s = charsrc(value);
   d = pDest + (y << 9) + x;
   for (r = 0; r < 8; r++) {
      for (c = 0; c < 8; c++)
         d[c] = lk[*s++ | precol];
      d += 512;
   }
}

void charblitlktrans(int x, int y, int value, int col, int lkup, int colshift)
{
   pBYTE s, d, lk;
   int r, c, precol;
   BYTE t = (BYTE)transcol;

   x += 32;
   if (x < 0) return;
   y += 32;
   if (y < 0) return;
   precol = col << colshift;
   lk = collookups[0] + (lkup << 10);
   s = charsrc(value);
   d = pScreen + (y << 9) + x;
   for (r = 0; r < 8; r++) {
      for (c = 0; c < 8; c++) {
         BYTE v = lk[*s++ | precol];
         if (v != t) d[c] = v;
      }
      d += 512;
   }
}
