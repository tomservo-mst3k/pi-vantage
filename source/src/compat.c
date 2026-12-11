/*
 * compat.c - DOS/DJGPP services for VAntAGE on Linux / Raspberry Pi
 *   uclock()/delay()            - DJGPP timing
 *   inportb()/outportb()        - software VGA DAC (palette) + status regs
 *   vt_fopen()                  - case-insensitive path lookup
 */
#define VT_NO_FOPEN_WRAP
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include "compat.h"
#include "vt_platform.h"

/* ------------------------------------------------------------------ */
uclock_t uclock(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return (uclock_t)ts.tv_sec * UCLOCKS_PER_SEC + ((uclock_t)ts.tv_nsec * UCLOCKS_PER_SEC) / 1000000000LL;
}

void delay(unsigned int ms)
{
   struct timespec ts;
   ts.tv_sec = ms / 1000;
   ts.tv_nsec = (long)(ms % 1000) * 1000000L;
   nanosleep(&ts, NULL);
}

/* ------------------------------------------------------------------ */
/* VGA DAC emulation                                                   */
/* ------------------------------------------------------------------ */
unsigned char vt_dac[256][3];        /* 6-bit values, like the real DAC */
volatile int vt_dac_dirty = 1;
int vt_overscan = 0;                 /* attribute controller reg 0x11 */
static int dac_w_index, dac_r_index, dac_w_comp, dac_r_comp;
static int attr_flipflop, attr_index;
static unsigned retrace_toggle;

void outportb(unsigned short port, unsigned char value)
{
   switch (port) {
   case 0x3c8:                       /* DAC write index */
      dac_w_index = value;
      dac_w_comp = 0;
      break;
   case 0x3c7:                       /* DAC read index */
      dac_r_index = value;
      dac_r_comp = 0;
      break;
   case 0x3c9:                       /* DAC data */
      vt_dac[dac_w_index][dac_w_comp] = value & 63;
      if (++dac_w_comp == 3) {
         dac_w_comp = 0;
         dac_w_index = (dac_w_index + 1) & 255;
      }
      vt_dac_dirty = 1;
      break;
   case 0x3c0:                       /* attribute controller */
      if (!attr_flipflop) attr_index = value & 0x1f;
      else if (attr_index == 0x11) { vt_overscan = value; vt_dac_dirty = 1; }
      attr_flipflop ^= 1;
      break;
   default:
      break;                         /* CRTC, PIC, PIT etc: ignored */
   }
}

unsigned char inportb(unsigned short port)
{
   unsigned char v;
   switch (port) {
   case 0x3c9:
      v = vt_dac[dac_r_index][dac_r_comp];
      if (++dac_r_comp == 3) {
         dac_r_comp = 0;
         dac_r_index = (dac_r_index + 1) & 255;
      }
      return v;
   case 0x3da:                       /* input status 1: resets attr flipflop */
      attr_flipflop = 0;
      retrace_toggle ^= 9;           /* alternate retrace/display bits */
      return (unsigned char)retrace_toggle;
   case 0x201:                       /* PC game port: nothing connected */
      return 0xff;
   default:
      return 0xff;
   }
}

/* ------------------------------------------------------------------ */
/* Case-insensitive fopen: tries the exact path first, then walks each */
/* component with strcasecmp. Write modes create files with the name   */
/* given if no case variant of it exists.                              */
/* ------------------------------------------------------------------ */
static int resolve(const char *path, char *out, size_t outsz, int last_may_be_missing)
{
   char tmp[1024];
   char *comp, *save = NULL;
   size_t len;

   if (strlen(path) >= sizeof(tmp)) return 0;
   strcpy(tmp, path);
   for (char *p = tmp; *p; p++) if (*p == '\\') *p = '/';

   if (tmp[0] == '/') strcpy(out, "/"); else strcpy(out, "");
   for (comp = strtok_r(tmp, "/", &save); comp; comp = strtok_r(NULL, "/", &save)) {
      char cand[1024];
      struct stat st;
      int found = 0;
      len = strlen(out);
      snprintf(cand, sizeof cand, "%s%s%s", out, (len && out[len - 1] != '/') ? "/" : "", comp);
      if (stat(cand, &st) == 0) {
         found = 1;
      } else {
         DIR *d = opendir(len ? out : ".");
         if (d) {
            struct dirent *e;
            while ((e = readdir(d))) {
               if (!strcasecmp(e->d_name, comp)) {
                  snprintf(cand, sizeof cand, "%s%s%s", out, (len && out[len - 1] != '/') ? "/" : "", e->d_name);
                  found = 1;
                  break;
               }
            }
            closedir(d);
         }
      }
      if (!found) {
         char *next = save && *save ? save : NULL;
         if (next || !last_may_be_missing) return 0;
      }
      if (strlen(cand) >= outsz) return 0;
      strcpy(out, cand);
   }
   return 1;
}

FILE *vt_fopen(const char *path, const char *mode)
{
   FILE *f;
   char real[1024];
   char p2[1024];
   if (!path) return NULL;
   snprintf(p2, sizeof p2, "%s", path);
   for (char *p = p2; *p; p++) if (*p == '\\') *p = '/';
   f = fopen(p2, mode);
   if (f) return f;
   if (resolve(p2, real, sizeof real, mode[0] != 'r'))
      return fopen(real, mode);
   return NULL;
}
