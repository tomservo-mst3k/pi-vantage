/*
 * vt_input.c - keyboard and system events for VAntAGE on Linux / Pi.
 * SDL key events are translated to PC (XT set 1) scancodes and matched
 * against VAntAGE's remappable scancodes[] table, exactly like the original
 * DOS keyboard interrupt handler (keyasm.s) did.
 */
#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "main.h"
#include "globals.h"
#include "nkeys.h"
#include "vt_platform.h"

extern BYTE lowkeys[NO_OF_KEYS + 1];
extern BYTE scancodes[NO_OF_KEYS];
extern BYTE KeyPressed;

static int quit;
int vt_script_frames;

int vt_scancode_from_sdl(int sc)
{
   if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
      static const unsigned char az[26] = { 30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,
                                            49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44 };
      return az[sc - SDL_SCANCODE_A];
   }
   if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0) return 2 + (sc - SDL_SCANCODE_1);
   if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10) return 59 + (sc - SDL_SCANCODE_F1);
   switch (sc) {
   case SDL_SCANCODE_ESCAPE: return 1;
   case SDL_SCANCODE_MINUS: return 12;
   case SDL_SCANCODE_EQUALS: return 13;
   case SDL_SCANCODE_BACKSPACE: return 14;
   case SDL_SCANCODE_TAB: return 15;
   case SDL_SCANCODE_LEFTBRACKET: return 26;
   case SDL_SCANCODE_RIGHTBRACKET: return 27;
   case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 28;
   case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return 29;
   case SDL_SCANCODE_SEMICOLON: return 39;
   case SDL_SCANCODE_APOSTROPHE: return 40;
   case SDL_SCANCODE_GRAVE: return 41;
   case SDL_SCANCODE_LSHIFT: return 42;
   case SDL_SCANCODE_BACKSLASH: case SDL_SCANCODE_NONUSHASH: return 43;
   case SDL_SCANCODE_COMMA: return 51;
   case SDL_SCANCODE_PERIOD: return 52;
   case SDL_SCANCODE_SLASH: case SDL_SCANCODE_KP_DIVIDE: return 53;
   case SDL_SCANCODE_RSHIFT: return 54;
   case SDL_SCANCODE_KP_MULTIPLY: return 55;
   case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return 56;
   case SDL_SCANCODE_SPACE: return 57;
   case SDL_SCANCODE_CAPSLOCK: return 58;
   case SDL_SCANCODE_NUMLOCKCLEAR: return 69;
   case SDL_SCANCODE_SCROLLLOCK: return 70;
   case SDL_SCANCODE_HOME: case SDL_SCANCODE_KP_7: return 71;
   case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return 72;
   case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_KP_9: return 73;
   case SDL_SCANCODE_KP_MINUS: return 74;
   case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return 75;
   case SDL_SCANCODE_KP_5: return 76;
   case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return 77;
   case SDL_SCANCODE_KP_PLUS: return 78;
   case SDL_SCANCODE_END: case SDL_SCANCODE_KP_1: return 79;
   case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return 80;
   case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return 81;
   case SDL_SCANCODE_INSERT: case SDL_SCANCODE_KP_0: return 82;
   case SDL_SCANCODE_DELETE: case SDL_SCANCODE_KP_PERIOD: return 83;
   case SDL_SCANCODE_F11: return 87;
   case SDL_SCANCODE_F12: return 88;
   case SDL_SCANCODE_PAUSE: return 69;
   }
   return 0;
}

static void setscan(int xt, int down)
{
   int n;
   if (!xt) return;
   if (down) KeyPressed = (BYTE)xt;
   for (n = 0; n < NO_OF_KEYS; n++)
      if (scancodes[n] == xt) lowkeys[n] = down ? 128 : 0;
}

/* ---- 0.4: trackball.  A USB trackball is a mouse: its motion goes into two
   counters a game can read (TKO Tommy reads them at c005 / c006), and its
   left button is player 1's button 1, so a trackball and one button can play.
   The device's own directions are the player's, whatever way the monitor is
   turned, so no rotation is applied. ---- */
int vt_trackball = 1;           /* setting "trackball" */
int vt_tballspeed = 100;        /* setting "tballspeed", percent */
static double tb_x, tb_y;
static BYTE mousekeys[3];

/* the ball's movement since the last call, in whole counts (for games
   without a trackball: key.c turns it into joystick directions) */
void vt_tball_take(int *dx, int *dy)
{
   static long lx, ly;
   long x = (long)tb_x, y = (long)tb_y;
   *dx = (int)(x - lx);
   *dy = (int)(y - ly);
   lx = x;
   ly = y;
}

UINT8 vt_tball_port(UINT32 offset, struct MemoryReadByte *mrb)
{
   (void)mrb;
   return (UINT8)(((offset & 1) ? (long)tb_x : (long)tb_y) & 0xff);   /* c005 across, c006 down */
}

static void mousebutton(int b, int down)
{
   static const int key[3] = { K_PL1_B1, K_PL1_B1, K_PL1_B2 };   /* left/middle: action 1; right: action 2 */
   if (b < 1 || b > 3) return;
   b--;
   if (down) { mousekeys[b] = 128; lowkeys[key[b]] = 128; }
   else if (mousekeys[b]) { mousekeys[b] = 0; if (b == 2 || (!mousekeys[0] && !mousekeys[1])) lowkeys[key[b]] = 0; }
}

void vt_input_init(void)
{
   quit = 0;
   tb_x = tb_y = 0;
   if (vt_trackball && !vt_headless && SDL_WasInit(SDL_INIT_VIDEO))
      SDL_SetRelativeMouseMode(SDL_TRUE);    /* motion without a pointer, even at the screen edge */
}

void vt_input_shutdown(void) { }

int vt_quit_requested(void) { return quit; }

void vt_pump_events(void)
{
   SDL_Event e;
   if (vt_headless && !SDL_WasInit(SDL_INIT_EVENTS)) return;
   while (SDL_PollEvent(&e)) {
      switch (e.type) {
      case SDL_QUIT:
         quit = 1;
         break;
      case SDL_KEYDOWN:
         if (!e.key.repeat) setscan(vt_scancode_from_sdl(e.key.keysym.scancode), 1);
         break;
      case SDL_KEYUP:
         setscan(vt_scancode_from_sdl(e.key.keysym.scancode), 0);
         break;
      case SDL_MOUSEMOTION:
         if (vt_trackball) {
            tb_x += e.motion.xrel * vt_tballspeed / 100.0;
            tb_y += e.motion.yrel * vt_tballspeed / 100.0;
         }
         break;
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP:
         if (vt_trackball) mousebutton(e.button.button, e.type == SDL_MOUSEBUTTONDOWN);
         break;
      default:
         break;
      }
   }
}

/* ---- scripted input for automated testing: VANTAGE_SCRIPT=
        "frame:KEY[:frames],frame:KEY..." with KEY one of the K_ names
        e.g. "300:COIN1,360:PL1_START,400:PL1_LEFT:60"  ---- */
typedef struct { int frame, key, len; } SCRIPTEV;
static SCRIPTEV script[64];
static int nscript = -1;

static int keyidx(const char *n)
{
   static const char *names[] = { "PL1_UP", "PL1_DOWN", "PL1_LEFT", "PL1_RIGHT", "PL1_B1", "PL1_B2", "PL1_B3", "PL1_START",
      "PL2_UP", "PL2_DOWN", "PL2_LEFT", "PL2_RIGHT", "PL2_B1", "PL2_B2", "PL2_B3", "PL2_START",
      "COIN1", "COIN2", "COIN3", "ESCAPE", "PAUSE", "UI", "UI_UP", "UI_DOWN", "UI_LEFT", "UI_RIGHT", "UI_SELECT",
      "RESET", "THROTTLE", "SCREENSHOT", "FPS", "FRAMESKIP" };
   int i;
   for (i = 0; i < (int)(sizeof names / sizeof names[0]); i++) if (!strcmp(n, names[i])) return i;
   return -1;
}

/* r39: attract-mode sound.  With attractsound off, a game is silent until
   COIN or START is pressed, and silent again once nobody has touched the
   joystick or buttons for 60 seconds (the game has gone back to its attract
   mode).  The mixer fades in and out (seal_sdl.c). */
int vt_attractsound = 1;
volatile int vt_attract_quiet = 0;
void vt_attract_tick(long frame)
{
   static int playing = 0;
   static long last = 0;
   int k, any = 0, start = 0;
   if (vt_attractsound) { vt_attract_quiet = 0; return; }
   for (k = K_PL1_UP; k <= K_PL2_START; k++) if (lowkeys[k]) any = 1;
   if (lowkeys[K_COIN1] || lowkeys[K_COIN2] || lowkeys[K_COIN3] || lowkeys[K_PL1_START] || lowkeys[K_PL2_START]) start = 1;
   if (start) { playing = 1; last = frame; }
   else if (any) last = frame;
   if (playing && frame - last > 60L * 60) playing = 0;
   if (getenv("VANTAGE_ATTRACT_TRACE") && vt_attract_quiet != !playing)   /* test hook */
      printf("attract sound: frame %ld %s\n", frame, playing ? "on (game started)" : "off (attract mode)");
   vt_attract_quiet = !playing;
}

void vt_script_tick(int frame)
{
   int i;
   if (nscript < 0) {
      const char *s = getenv("VANTAGE_SCRIPT");
      char buf[1024], *tok, *save = NULL;
      nscript = 0;
      if (!s) return;
      snprintf(buf, sizeof buf, "%s", s);
      for (tok = strtok_r(buf, ",", &save); tok && nscript < 64; tok = strtok_r(NULL, ",", &save)) {
         char name[32] = "";
         int f = 0, len = 6;
         if (sscanf(tok, "%d:%31[A-Z0-9_]:%d", &f, name, &len) >= 2) {
            int k = keyidx(name);
            if (k >= 0) { script[nscript].frame = f; script[nscript].key = k; script[nscript].len = len; nscript++; }
         }
      }
   }
   for (i = 0; i < nscript; i++) {
      if (frame == script[i].frame) lowkeys[script[i].key] = 128;
      if (frame == script[i].frame + script[i].len) lowkeys[script[i].key] = 0;
   }
   {  /* 0.4 test hook: VANTAGE_TBSCRIPT="frame:dx:dy:frames,..." rolls the trackball
         dx, dy counts a frame for that many frames */
      static int tbn = -1, tf[32], tx[32], ty[32], tl[32];
      if (tbn < 0) {
         const char *t = getenv("VANTAGE_TBSCRIPT");
         tbn = 0;
         while (t && *t && tbn < 32) {
            if (sscanf(t, "%d:%d:%d:%d", &tf[tbn], &tx[tbn], &ty[tbn], &tl[tbn]) == 4) tbn++;
            t = strchr(t, ',');
            if (t) t++;
         }
      }
      for (i = 0; i < tbn; i++)
         if (frame >= tf[i] && frame < tf[i] + tl[i]) { tb_x += tx[i]; tb_y += ty[i]; }
   }
}
