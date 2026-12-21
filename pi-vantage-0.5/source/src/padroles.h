/* padroles.h - pi-VAntAGE 0.4.2: which button of a pad is SELECT (back),
   START and GUIDE (home), without a joystick.cfg.

   Raw button numbers differ from pad to pad, so the default Esc / System menu
   combination (SELECT + START) first asks SDL's game controller database
   (built in, plus an optional gamecontrollerdb.txt next to the program), which
   names those buttons for most USB pads.  A pad SDL doesn't know falls back to
   the old layout: buttons 8 and 9 on a pad with ten or more buttons, the last
   two buttons on a smaller one.

   Used by both the emulator (control.c) and the game menu (vantage-menu.c). */
#ifndef PADROLES_H
#define PADROLES_H
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int back, start, guide; } PadRoles;   /* button numbers, -1 = none */

static void padroles_init(void)
{
   static int done;
   if (done) return;
   done = 1;
   /* the game controller subsystem holds SDL's mapping list (older SDL 2 only
      has it after this); it doesn't open any pad */
   SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
   SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");   /* optional; fails quietly */
}

/* the button number in a mapping string's "name:bN", or -1 */
static int padroles_tok(const char *m, const char *name)
{
   size_t n = strlen(name);
   const char *p = m;
   while ((p = strstr(p, name)) != NULL) {
      if ((p == m || p[-1] == ',') && p[n] == ':' && p[n + 1] == 'b' && p[n + 2] >= '0' && p[n + 2] <= '9')
         return atoi(p + n + 2);
      p += n;
   }
   return -1;
}

static void padroles(SDL_Joystick *j, PadRoles *r)
{
   int nb = j ? SDL_JoystickNumButtons(j) : 0;
   char *m;
   r->back = r->start = r->guide = -1;
   if (!j) return;
   padroles_init();
   if ((m = SDL_GameControllerMappingForGUID(SDL_JoystickGetGUID(j))) != NULL) {
      r->back = padroles_tok(m, "back");
      r->start = padroles_tok(m, "start");
      r->guide = padroles_tok(m, "guide");
      SDL_free(m);
   }
   if (r->back < 0 || r->start < 0 || r->back == r->start || r->back >= nb || r->start >= nb) {
      r->back = r->start = r->guide = -1;               /* not a known pad: guess from the button count */
      if (nb >= 10) { r->back = 8; r->start = 9; if (nb > 10) r->guide = 10; }
      else if (nb >= 4) { r->back = nb - 2; r->start = nb - 1; }
   }
   if (r->guide >= nb || r->guide == r->back || r->guide == r->start) r->guide = -1;
}

#endif
