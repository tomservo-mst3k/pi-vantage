/* 0.4.8: the system volume, 0 to 11, shared by the menu (menu sounds) and the emulator (game sound).
   A logarithmic taper: every step is a fixed number of decibels, 0 is mute.
   4 is the default and is exactly the loudness of earlier versions; 11 goes one louder. */
#ifndef VT_SYSVOL_H
#define VT_SYSVOL_H
#include <math.h>
#define SYSVOL_MAX 11
#define SYSVOL_DEFAULT 4
#define SYSVOL_DB_DOWN 6.0f      /* dB per step below the default (4 = 0 dB, 1 = -18 dB) */
#define SYSVOL_DB_UP 1.5f        /* dB per step above the default (11 = +10.5 dB, about 3 times) */
static inline float sysvol_gain(int n)
{
   if (n <= 0) return 0.0f;
   if (n > SYSVOL_MAX) n = SYSVOL_MAX;
   return powf(10.0f, (n < SYSVOL_DEFAULT ? (n - SYSVOL_DEFAULT) * SYSVOL_DB_DOWN : (n - SYSVOL_DEFAULT) * SYSVOL_DB_UP) / 20.0f);
}
#endif
