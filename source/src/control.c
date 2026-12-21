/*
 * control.c - joystick support for VAntAGE on Linux / Raspberry Pi (SDL2).
 * Replaces the PC game-port, Sidewinder, GamePad Pro and parallel-port PSX
 * pad drivers. Any USB stick, pad or arcade encoder SDL can open works.
 * The original remappable button model is kept: 10 buttons per stick
 * (joyidx[0..9] = stick 1, joyidx[10..19] = stick 2), editable from the
 * in-game menu and saved to keys/default.joy and keys/<game>.joy.
 */
#include <SDL.h>
#include "main.h"
#include "globals.h"
#include "nkeys.h"
#include "control.h"
#include "padroles.h"       /* 0.4.2: SELECT / START / GUIDE of a pad without joystick.cfg */

extern BYTE lowkeys[NO_OF_KEYS+1];
static BYTE joykeys[NO_OF_KEYS+1];
extern pINPUTS pInputs;

#define MAXSTICKS 2
static SDL_Joystick *sticks[MAXSTICKS];
static int nosticks;
static PadRoles roles[MAXSTICKS];   /* 0.4.2 */
#define DEADZONE 12000

/* default joystick setup (same as the DOS version) */
static int sdefjoyidx[NO_JOY_CONFIGS]=
{
   K_PL1_B1, K_PL1_B2, K_PL1_B3, K_UI, K_UI_SELECT, K_PAUSE, K_RESET, K_ESCAPE, K_COIN1, K_PL1_START,
   K_PL1_B1, K_PL1_B2, K_PL1_B3, K_THROTTLE, K_SCREENSHOT, K_FPS, K_RESET, K_ESCAPE, K_COIN2, K_PL2_START
};

int joyidx[NO_JOY_CONFIGS];
int defjoyidx[NO_JOY_CONFIGS];

/* r16: global joystick buttons, set in the game menu (System > Configure
   joystick) and kept in joystick.cfg as SDL button numbers, so any button
   on any stick or pad can be used, not just the first ten.  Stick 1 plays
   player 1, stick 2 player 2.  A game given its own joystick setup in
   VAntAGE's Tab menu (keys/<game>.joy) keeps the original model. */
/* r25: a SHIFT (hotkey) button, as on an I-PAC or in EmulationStation /
   RetroArch.  While it is held, the buttons given shifted functions do
   those instead (exit, pause, VAntAGE menu, coin, reset, screenshot).  The
   shift button's own function (normally START) is sent when it is let go,
   if no shifted function was used meanwhile. */
enum { G_B1, G_B2, G_B3, G_START, G_COIN, G_EXIT, G_PAUSE, G_VMENU,
       G_HOT, G_SEXIT, G_SPAUSE, G_SVMENU, G_SCOIN, G_SRESET, G_SSHOT, G_N };
#define G_NORMAL G_HOT                      /* G_B1..G_VMENU: ordinary functions */
static const char *gname[G_N] = { "button1", "button2", "button3", "start", "coin", "exit", "pause", "vmenu",
   "hotkey", "shift_exit", "shift_pause", "shift_vmenu", "shift_coin", "shift_reset", "shift_screenshot" };
static int gbtn[G_N];
static int gcfg_on;
#define HOT_PULSE 6                         /* frames the shift button's own function is sent for */

static void load_gcfg(void)
{
   FILE *f = fopen("joystick.cfg", "r");
   char line[128];
   int i, any = 0, lock[G_N];
   for (i = 0; i < G_N; i++) { gbtn[i] = -1; lock[i] = 0; }
   gcfg_on = 0;
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char key[32];
      int v;
      if (line[0] == '#') continue;
      if (sscanf(line, " %31[a-z0-9_] = %d", key, &v) != 2) continue;
      for (i = 0; i < G_N; i++) if (!strcmp(key, gname[i])) gbtn[i] = v;
      /* r27: lock_exit=1 etc. turn a shifted function off (System > SHIFT functions) */
      if (!strncmp(key, "lock_", 5))
         for (i = G_SEXIT; i < G_N; i++) if (!strcmp(key + 5, gname[i] + 6)) lock[i] = v != 0;
   }
   fclose(f);
   /* r27: a file with no button set at all (a setup stepped through without
      pressing anything) is ignored, as if there were none */
   for (i = 0; i < G_NORMAL; i++) if (gbtn[i] >= 0) any = 1;
   gcfg_on = any;
   /* r27: SHIFT unset (files from before r25, or skipped in r25/r26) is START,
      and SHIFT + exit unset is COIN, so a pad can always get out of a game;
      lock_exit=1 is the way to turn that combo off */
   if (gbtn[G_HOT] < 0) gbtn[G_HOT] = gbtn[G_START];
   if (gbtn[G_SEXIT] < 0 && gbtn[G_HOT] >= 0 && gbtn[G_COIN] >= 0 && gbtn[G_COIN] != gbtn[G_HOT]) {
      int clash = 0;
      for (i = G_SEXIT; i < G_N; i++) if (gbtn[i] == gbtn[G_COIN]) clash = 1;
      if (!clash) gbtn[G_SEXIT] = gbtn[G_COIN];
   }
   for (i = G_SEXIT; i < G_N; i++) if (lock[i]) gbtn[i] = -1;
}

static void keystate(int k, int on)
{
   if (on) { joykeys[k] = 128; lowkeys[k] = 128; }
   else if (joykeys[k]) { joykeys[k] = 0; lowkeys[k] = 0; }
}

/* test hook: VANTAGE_VJOY="frame:button:frames,..." presses buttons of a
   virtual pad (button numbers as in joystick.cfg).  r26: SDL's virtual
   joystick calls (SDL 2.0.14+) are looked up at run time, never linked:
   linking them made the emulator fail to load at all on systems with an
   older SDL, such as Raspberry Pi OS Buster (SDL 2.0.9). */
static int (*p_attach)(int, int, int, int);
static int (*p_setbtn)(SDL_Joystick *, int, Uint8);
static int (*p_setaxis)(SDL_Joystick *, int, Sint16);   /* 0.4.2: button 16 in the test spec pulls the stick down */
static void vjoy_attach(void)
{
   void *lib = SDL_LoadObject("libSDL2-2.0.so.0");
   if (!lib) return;
   p_attach = (int (*)(int, int, int, int))SDL_LoadFunction(lib, "SDL_JoystickAttachVirtual");
   p_setbtn = (int (*)(SDL_Joystick *, int, Uint8))SDL_LoadFunction(lib, "SDL_JoystickSetVirtualButton");
   p_setaxis = (int (*)(SDL_Joystick *, int, Sint16))SDL_LoadFunction(lib, "SDL_JoystickSetVirtualAxis");
   if (p_attach && p_setbtn) p_attach(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 16, 1);
   else p_setbtn = NULL;
}

static void vjoy_tick(void)
{
   {
   static long frame;
   static const char *spec;
   const char *p;
   int b, down[17];
   if (!spec && !(spec = getenv("VANTAGE_VJOY"))) return;
   if (!nosticks || !p_setbtn) return;
   frame++;
   memset(down, 0, sizeof down);
   for (p = spec; *p; ) {
      long at = 0, len = 0; int btn = -1;
      if (sscanf(p, "%ld:%d:%ld", &at, &btn, &len) == 3 && btn >= 0 && btn < 17 && frame >= at && frame < at + len) down[btn] = 1;
      while (*p && *p != ',') p++;
      if (*p == ',') p++;
   }
   if (p_setbtn) for (b = 0; b < 16; b++) p_setbtn(sticks[0], b, down[b]);
   if (p_setaxis) p_setaxis(sticks[0], 1, down[16] ? 32767 : 0);
   }
}

void checkcontroller(void)
{
   int i, n;
   memset(joykeys, 0, NO_OF_KEYS + 1);
   if (getenv("VANTAGE_NOJOY")) { joytype = JOY_NONE; return; }
   if (!SDL_WasInit(SDL_INIT_JOYSTICK) && SDL_InitSubSystem(SDL_INIT_JOYSTICK) < 0) {
      joytype = JOY_NONE;
      return;
   }
   if (getenv("VANTAGE_VJOY")) vjoy_attach();   /* test hook: a virtual 16-button pad */
   n = SDL_NumJoysticks();
   nosticks = 0;
   for (i = 0; i < n && nosticks < MAXSTICKS; i++) {
      sticks[nosticks] = SDL_JoystickOpen(i);
      if (sticks[nosticks]) {
         loginfo("Joystick %d: %s (%d axes, %d hats, %d buttons)", nosticks,
                 SDL_JoystickName(sticks[nosticks]), SDL_JoystickNumAxes(sticks[nosticks]),
                 SDL_JoystickNumHats(sticks[nosticks]), SDL_JoystickNumButtons(sticks[nosticks]));
         padroles(sticks[nosticks], &roles[nosticks]);
         loginfo("Joystick %d: default SELECT = %d, START = %d, GUIDE = %d (-1: none)", nosticks,
                 roles[nosticks].back, roles[nosticks].start, roles[nosticks].guide);
         nosticks++;
      }
   }
   if (nosticks) {
      if (joytype == JOY_NONE) joytype = JOY_2BUTTON;
   } else
      joytype = JOY_NONE;
}

void calibratejoy(void) { }

static void dir(int on, int key, int uikey)
{
   if (on) { JOYDIRSET(key) JOYDIRSET(uikey) }
   else    { JOYDIRCLEAR(key) JOYDIRCLEAR(uikey) }
}

/* Some USB pads (e.g. the Gravis GamePad Pro USB, axes 0..255) report
   their axes as 0 - full up/left - until the pad sends its first report,
   which only happens when something on it changes. Treat the axes as centred
   until any input on that pad changes, so a stale value can't hold a
   direction down. */
static int stick_live[MAXSTICKS];
static Sint16 stick_base[MAXSTICKS][3];

void handlejoystick(void)
{
   int s, b;
   static const int gkeys[] = { K_PL1_B1, K_PL1_B2, K_PL1_B3, K_PL1_START, K_PL2_B1, K_PL2_B2, K_PL2_B3, K_PL2_START,
                                K_COIN1, K_COIN2, K_ESCAPE, K_PAUSE, K_UI, K_UI_SELECT, K_RESET, K_SCREENSHOT };
   static int hk_was[MAXSTICKS], hk_used[MAXSTICKS], hk_pulse[MAXSTICKS];
   static int exit_by_combo;
   int exitcombo = 0;
   BYTE gwant[NO_OF_KEYS + 1];
   if (!nosticks) return;
   memset(gwant, 0, sizeof gwant);
   vjoy_tick();
   SDL_JoystickUpdate();
   for (s = 0; s < nosticks; s++) {
      SDL_Joystick *j = sticks[s];
      int up = 0, down = 0, left = 0, right = 0, p2 = s << 3;
      int nb;
      if (!stick_live[s]) {
         static int seen[MAXSTICKS];
         Sint16 ax = SDL_JoystickNumAxes(j) >= 1 ? SDL_JoystickGetAxis(j, 0) : 0;
         Sint16 ay = SDL_JoystickNumAxes(j) >= 2 ? SDL_JoystickGetAxis(j, 1) : 0;
         Sint16 hb = SDL_JoystickNumHats(j) >= 1 ? SDL_JoystickGetHat(j, 0) : 0;
         int i, btn = 0;
         for (i = 0; i < SDL_JoystickNumButtons(j); i++) btn |= SDL_JoystickGetButton(j, i);
         if (!seen[s]) { stick_base[s][0] = ax; stick_base[s][1] = ay; stick_base[s][2] = hb; seen[s] = 1; }
         if (btn || hb || ax != stick_base[s][0] || ay != stick_base[s][1] ||
             (ax > -DEADZONE && ax < DEADZONE && ay > -DEADZONE && ay < DEADZONE))
            stick_live[s] = 1;
      }
      if (stick_live[s] && SDL_JoystickNumAxes(j) >= 2) {
         int ax = SDL_JoystickGetAxis(j, 0), ay = SDL_JoystickGetAxis(j, 1);
         left = ax < -DEADZONE; right = ax > DEADZONE;
         up = ay < -DEADZONE;   down = ay > DEADZONE;
      }
      if (SDL_JoystickNumHats(j) >= 1) {
         Uint8 h = SDL_JoystickGetHat(j, 0);
         up |= (h & SDL_HAT_UP) != 0;     down |= (h & SDL_HAT_DOWN) != 0;
         left |= (h & SDL_HAT_LEFT) != 0; right |= (h & SDL_HAT_RIGHT) != 0;
      }
      dir(up, K_PL1_UP + p2, K_UI_UP);
      dir(down, K_PL1_DOWN + p2, K_UI_DOWN);
      dir(left, K_PL1_LEFT + p2, K_UI_LEFT);
      dir(right, K_PL1_RIGHT + p2, K_UI_RIGHT);
      nb = SDL_JoystickNumButtons(j);
      if (gcfg_on) {                /* r16: global setup from joystick.cfg */
         int hk = gbtn[G_HOT], f;
         int hkdown = hk >= 0 && hk < nb && SDL_JoystickGetButton(j, hk);
         int shifted[G_N];          /* r25: buttons taken by a shifted function right now */
         memset(shifted, 0, sizeof shifted);
         if (hkdown && !hk_was[s]) hk_used[s] = 0;
         if (hkdown)
            for (f = G_SEXIT; f < G_N; f++)
               if (gbtn[f] >= 0 && gbtn[f] != hk && gbtn[f] < nb && SDL_JoystickGetButton(j, gbtn[f])) {
                  static const int skey[G_N] = { [G_SEXIT] = K_ESCAPE, [G_SPAUSE] = K_PAUSE, [G_SVMENU] = K_UI,
                                                 [G_SCOIN] = K_COIN1, [G_SRESET] = K_RESET, [G_SSHOT] = K_SCREENSHOT };
                  int k = skey[f];
                  if (f == G_SCOIN && s) k = K_COIN2;
                  gwant[k] = 1;
                  hk_used[s] = 1;
                  shifted[f] = 1;
               }
         if (!hkdown && hk_was[s] && !hk_used[s]) hk_pulse[s] = HOT_PULSE;   /* a tap of SHIFT alone */
         hk_was[s] = hkdown;
         {
            int pulse = hk_pulse[s] > 0;
            if (pulse) hk_pulse[s]--;
            /* an ordinary function: its button is down, unless that button is
               SHIFT (sent on release instead) or is busy with a shifted function */
#define GP(f) (gbtn[f] >= 0 && gbtn[f] < nb && \
               (gbtn[f] == hk ? pulse : (SDL_JoystickGetButton(j, gbtn[f]) && !(hkdown && busy(gbtn[f])))))
#define busy(btn) (shifted[G_SEXIT] && gbtn[G_SEXIT] == (btn) || shifted[G_SPAUSE] && gbtn[G_SPAUSE] == (btn) || \
                   shifted[G_SVMENU] && gbtn[G_SVMENU] == (btn) || shifted[G_SCOIN] && gbtn[G_SCOIN] == (btn) || \
                   shifted[G_SRESET] && gbtn[G_SRESET] == (btn) || shifted[G_SSHOT] && gbtn[G_SSHOT] == (btn))
            gwant[s ? K_PL2_B1 : K_PL1_B1] |= GP(G_B1);
            gwant[s ? K_PL2_B2 : K_PL1_B2] |= GP(G_B2);
            gwant[s ? K_PL2_B3 : K_PL1_B3] |= GP(G_B3);
            gwant[s ? K_PL2_START : K_PL1_START] |= GP(G_START);
            gwant[s ? K_COIN2 : K_COIN1] |= GP(G_COIN);
            gwant[K_ESCAPE] |= GP(G_EXIT);
            gwant[K_PAUSE] |= GP(G_PAUSE);
            gwant[K_UI] |= GP(G_VMENU);
            gwant[K_UI_SELECT] |= GP(G_B1);   /* select in VAntAGE's Tab menu */
#undef busy
#undef GP
         }
         continue;
      }
      for (b = 0; b < 10; b++) {
         int idx = s * 10 + b;
         if (b < nb && SDL_JoystickGetButton(j, b)) JOYSET(idx)
         else JOYCLEAR(idx)
      }
      /* r27: without joystick.cfg, START + SELECT held together leave the game, as in the menu.
         0.4.2: which buttons those are comes from SDL's pad database (padroles.h), not fixed numbers;
         a GUIDE / home button alone leaves too */
      if (!GameHasSetJoy) {
         int bk = roles[s].back, st = roles[s].start, gd = roles[s].guide;
         if (bk >= 0 && st >= 0 && bk < nb && st < nb && SDL_JoystickGetButton(j, bk) && SDL_JoystickGetButton(j, st)) exitcombo = 1;
         if (gd >= 0 && gd < nb && SDL_JoystickGetButton(j, gd)) exitcombo = 1;
      }
   }
   if (gcfg_on) {
      for (s = 0; s < (int)(sizeof gkeys / sizeof gkeys[0]); s++) keystate(gkeys[s], gwant[gkeys[s]]);
   } else if (exitcombo || exit_by_combo) {
      keystate(K_ESCAPE, exitcombo);
      exit_by_combo = exitcombo;
   }
}

/* kept for source compatibility with ui.c */
void readstandardjoy(void) { handlejoystick(); }
void readsidewinder(void) { }
void readgamepadpro(void) { }
void readpsxpad(void) { }
void setgenjoy(unsigned long int inval, int joyno, unsigned long int *dirs, unsigned long int *buts)
{ (void)inval; (void)joyno; (void)dirs; (void)buts; }

void getdefjoy(void)
{
   int n;
   FILE *fJoy;
   static char buffer[256];
   for (n = 0; n < NO_JOY_CONFIGS; n++) {
      joyidx[n] = sdefjoyidx[n];
      defjoyidx[n] = sdefjoyidx[n];
   }
   fJoy = fopen("keys/default.joy", "rb");
   if (fJoy) {
      if (fread(joyidx, sizeof(int), NO_JOY_CONFIGS, fJoy) == NO_JOY_CONFIGS)
         memcpy(defjoyidx, joyidx, NO_JOY_CONFIGS * sizeof(int));
      fclose(fJoy);
   }
   sprintf(buffer, "keys/%s.joy", pBoard->name);
   fJoy = fopen(buffer, "rb");
   if (fJoy) {
      GameHasSetJoy = TRUE;
      if (fread(joyidx, sizeof(int), NO_JOY_CONFIGS, fJoy) != NO_JOY_CONFIGS) { }
      fclose(fJoy);
   }
   load_gcfg();
   if (GameHasSetJoy) gcfg_on = 0;  /* this game's own setup wins */
   if (gcfg_on) loginfo("Joystick: buttons from joystick.cfg");
}

void savedefjoy(void)
{
   FILE *fDefJoy = fopen("keys/default.joy", "wb");
   if (fDefJoy) {
      fwrite(defjoyidx, sizeof(int), NO_JOY_CONFIGS, fDefJoy);
      fclose(fDefJoy);
   }
}

void savegamejoy(void)
{
   FILE *fGameJoy;
   char buffer[256];
   if (!GameHasSetJoy) return;
   sprintf(buffer, "keys/%s.joy", pBoard->name);
   fGameJoy = fopen(buffer, "wb");
   if (fGameJoy) {
      fwrite(joyidx, sizeof(int), NO_JOY_CONFIGS, fGameJoy);
      fclose(fGameJoy);
   }
}
