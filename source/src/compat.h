/*
 * compat.h - VAntAGE for Linux / Raspberry Pi
 * Replaces the DJGPP / DOS headers (dos.h, dpmi.h, go32.h, sys/farptr.h).
 * Port I/O to the VGA DAC is emulated in software (vga_emu.c) so the
 * original palette code in every driver runs unchanged.
 */
#ifndef _VT_COMPAT_H_
#define _VT_COMPAT_H_

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>

/* ---- DOS string helpers ---- */
#define stricmp  strcasecmp
#define strcmpi  strcasecmp
#define strnicmp strncasecmp
static inline char *vt_strlwr(char *s) { char *p = s; for (; *p; p++) *p = (char)tolower((unsigned char)*p); return s; }
static inline char *vt_strupr(char *s) { char *p = s; for (; *p; p++) *p = (char)toupper((unsigned char)*p); return s; }
#define strlwr vt_strlwr
#define strupr vt_strupr

/* ---- timing (DJGPP uclock: 1193180 ticks per second) ---- */
typedef long long uclock_t;
#define UCLOCKS_PER_SEC 1193180LL
uclock_t uclock(void);
void delay(unsigned int ms);

/* ---- emulated port I/O (VGA DAC / status registers) ---- */
unsigned char inportb(unsigned short port);
void outportb(unsigned short port, unsigned char value);
#define inp(p)      inportb(p)
#define outp(p, v)  outportb(p, v)

/* ---- DPMI / selectors: meaningless on Linux ---- */
#define _my_ds() 0
#define _my_cs() 0
#define _dos_ds  0

/* ---- case-insensitive file open (ROMS/roms, PACMAN.ZIP/pacman.zip) ---- */
FILE *vt_fopen(const char *path, const char *mode);
#ifndef VT_NO_FOPEN_WRAP
#define fopen vt_fopen
#endif

#endif
