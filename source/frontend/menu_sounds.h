/* menu_sounds.h - the two little sounds of the menu, made from arithmetic (no sound files):
     click  a very soft, short "tick" when the list moves
     pew    a faint falling zap, like a shot in Space Invaders or Galaga, when a game starts
   Both are mono, signed 16 bit, at MS_RATE.  The caller frees the buffers. */
#ifndef MENU_SOUNDS_H
#define MENU_SOUNDS_H
#include <math.h>
#include <stdlib.h>

#define MS_RATE 48000
#define MS_CLICK_VOL 0.10      /* of full scale: a whisper */
#define MS_PEW_VOL   0.12      /* faint */

static short *ms_click(int *n)
{
   int len = MS_RATE * 28 / 1000, i;
   short *b = malloc((size_t)len * sizeof *b);
   if (!b) { *n = 0; return NULL; }
   for (i = 0; i < len; i++) {
      double t = (double)i / MS_RATE;
      double env = exp(-t / 0.0050) * (1.0 - exp(-t / 0.0005));         /* soft start (no pop), quick fade */
      double s = 0.70 * sin(6.2831853 * 1650.0 * t) + 0.22 * sin(6.2831853 * 2475.0 * t)
               + 0.38 * sin(6.2831853 * 420.0 * t) * exp(-t / 0.009);    /* a small wooden "tock" under the tick */
      b[i] = (short)(s * env * MS_CLICK_VOL * 32767.0 * 0.9);
   }
   *n = len;
   return b;
}

static short *ms_pew(int *n)
{
   int len = MS_RATE * 210 / 1000, i;
   short *b = malloc((size_t)len * sizeof *b);
   double ph = 0;
   if (!b) { *n = 0; return NULL; }
   for (i = 0; i < len; i++) {
      double t = (double)i / MS_RATE;
      double f = 2200.0 * exp(-t / 0.055) + 240.0;                       /* a quick fall in pitch */
      double env = (1.0 - exp(-t / 0.0015)) * exp(-t / 0.085);
      double s;
      if (i > len - MS_RATE / 50) env *= (double)(len - i) / (MS_RATE / 50);   /* last 20 ms fade out */
      ph += 6.2831853 * f / MS_RATE;
      /* a square wave built from its first three odd harmonics: arcade-like, without the harsh edge */
      s = sin(ph) + sin(3 * ph) / 3.0 + sin(5 * ph) / 5.0;
      b[i] = (short)(s * env * MS_PEW_VOL * 32767.0 * 0.75);
   }
   *n = len;
   return b;
}
#endif
