/*
 * vantage-menu.c - game menu for VAntAGE on the Raspberry Pi
 *
 * A full-screen, joystick-driven game menu: a smoothly scrolling list of
 * games over a soft, darkened screenshot of the selected game, with a crisp
 * preview and the game's details beside it. Screenshots come from three
 * places, best first:
 *   snapshot/<game>.pcx   an F12 screenshot taken in the game
 *   snaps/<game>.png/.jpg downloaded from the Arcade Database
 *                         (adb.arcadeitalia.net, by motoschifo) with curl,
 *                         or put there by the user
 *   snaps/<game>.ppm      made from the user's own ROMs: the emulator runs
 *                         the game headless (-snapshot) and keeps its most
 *                         colourful frame; several at once on multi-core Pis
 *
 * Text uses SDL2_ttf (loaded at run time if installed, with the DejaVu
 * fonts) and falls back to VAntAGE's own 8x8 font, so nothing extra is
 * required to run it.
 *
 * Controls (keyboard / arcade encoder such as a PiCoder, or any joystick):
 *   Up/Down        move            Left/Right   page up/down
 *   Button 1/Enter play            Button 2     game options
 *   1P Start/Tab   next list tab   Coin/Backspace previous tab   Esc  system menu
 *
 * Build: gcc -O2 -I../src vantage-menu.c -o vantage-menu $(sdl2-config --cflags --libs) -ldl -lm -lz
 * Licence: as VAntAGE (see VANTAGE.DOC) - free for non-commercial use.
 */
#include <SDL.h>
/* r31: the menu's clock.  SDL's restarts from 0 each time the menu hands the
   screen to a game (SDL_Quit/SDL_Init), which froze timers set before the
   game - the logo badge until the new clock caught up, and the screensaver
   and messages misjudged their times.  This one carries on across games. */
static Uint32 ticks_base;
static Uint32 fe_ticks(void) { return SDL_GetTicks() + ticks_base; }
#define SDL_GetTicks() fe_ticks()
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <signal.h>
#include <termios.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>
#include <dirent.h>
#include <dlfcn.h>
#include <zlib.h>
#include <sys/stat.h>
#include <math.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <errno.h>
#ifdef __GLIBC__
#include <execinfo.h>         /* r35: backtrace in the crash log */
#endif
#include "vt_png.h"         /* 0.3: Up + Coin screen captures */
#include "version.h"          /* VT_RELEASE, from ../src */
#include "hsfmt.h"            /* where each game keeps its top score (gen_hsfmt.py) */
#include "fourway.h"          /* games built for a 4-way joystick, from ../src */
#include "ctlinfo.h"          /* r31: players, joystick and button names (gen_controls.py) */
#include "trivia.h"           /* r32: release year, maker, production estimates, facts (gen_trivia.py) */

#define MAXG 256
static int set_autosnaps;      /* 0 off, 1 make, 2 download, 3 download else make */
static int set_snapmode_seen;
static char set_font_bold[256], set_font_reg[256];

typedef struct {
   char kind;                 /* 'S' supported, 'R' roadmap */
   char name[32], desc[96], parent[32], family[64], note[128];
   char orig[96];             /* r33: the catalogue's name; desc may be renamed by the user */
   int cpus, origrot;
   int have;                  /* ROMs found */
} GAME;

/* per-game options, stored in fe.cfg */
typedef struct {
   char name[32];
   int orient;   /* 0 auto, 1 original rotation, 2 rotate left, 3 rotate right */
   int scan;     /* -1 default, 0 off, 1 on (r13), 25/50/75/100 = strength in percent (r14) */
   int fskip;    /* -1 default, 0..11 */
   int smooth;   /* -1 default, 0, 1 */
   int speed;    /* percent, 100 = arcade speed */
   int joy;      /* r23: -1 default, 0 8-way (no filter), 1 4-way */
   int assist;   /* turn assist 0-50 (r24; r23 stored frames), -1 default, 0 off */
   int asnd;     /* r39: attract-mode sound: -1 as all games, 0 off, 1 on */
   int swap12;   /* swap game action buttons 1 and 2 */
} GOPT;

static GAME games[MAXG];
static int ngames;
static GOPT gopts[MAXG];
static int ngopts;

/* global settings */
static int set_rotdisplay = 0;   /* rotate picture for a rotated monitor */
static int set_hidemissing = 0;
static char set_autostart[32] = "";
static char set_lastgame[32] = "";
static int set_pixelperfect = 0;
static int set_kiosk = 0;        /* 0.2: kiosk mode - settings locked, System menu cut down */
static int set_attractall = -1; /* r39: attract-mode sound for all games: -1 vantage.cfg, 0 off, 1 on */
static int set_scanall = -1;    /* r14: scanlines for all games: -1 vantage.cfg, 0 off, 25..100 */
static int set_saver = 10;      /* r14: screensaver after this many idle minutes (0 = never) */
static int set_saverstyle = 0;  /* 0 slideshow of screenshots, 1 dim the menu, 2 blank */
static int set_assistscale;      /* r24: fe.cfg's turn assist values are 0-50, not frames */
static int set_hidelaunch = 1;  /* r22: keep the text console blank and quiet around games */

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *target;
static int W, H;
static SDL_Joystick *joys[4];
static int njoys;
static int joylive[4], joyheld;   /* see joy_mark_live() */
static Uint32 joyopened[4];
static int running = 1;

/* ---- r35: the menu's own log, vantage-menu.log in the VAntAGE folder.  What the
        menu did (start, each game launched and how it ended, the screen handed
        back and forth) and why it stopped, so a menu that drops back to the
        command line can be traced.  Each line is flushed as it's written; a
        crash adds the signal and a backtrace.  Kept under 1 MB: at start a
        bigger log becomes vantage-menu.log.old. ---- */
static FILE *mlog_f;
static volatile sig_atomic_t quit_sig;   /* SIGINT/SIGTERM/SIGHUP received */
static char exit_why[200] = "";          /* why the menu is stopping */
static int exit_bad;                     /* 1: say so on the terminal too */

static void mlog(const char *fmt, ...)
{
   char ts[32];
   struct timespec tv;
   struct tm tm;
   va_list ap;
   if (!mlog_f) return;
   clock_gettime(CLOCK_REALTIME, &tv);
   localtime_r(&tv.tv_sec, &tm);
   strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &tm);
   fprintf(mlog_f, "%s.%03ld ", ts, tv.tv_nsec / 1000000);
   va_start(ap, fmt);
   vfprintf(mlog_f, fmt, ap);
   va_end(ap);
   fputc('\n', mlog_f);
   fflush(mlog_f);
}

static void mlog_open(void)
{
   struct stat st;
   if (stat("vantage-menu.log", &st) == 0 && st.st_size > 1024 * 1024) rename("vantage-menu.log", "vantage-menu.log.old");
   mlog_f = fopen("vantage-menu.log", "a");
}

static long mem_kb(void)                 /* the menu's memory use (VmRSS) */
{
   FILE *f = fopen("/proc/self/status", "r");
   char line[128];
   long kb = -1;
   if (!f) return -1;
   while (fgets(line, sizeof line, f)) if (sscanf(line, "VmRSS: %ld", &kb) == 1) break;
   fclose(f);
   return kb;
}

static void set_exit_why(int bad, const char *fmt, ...)
{
   va_list ap;
   if (exit_why[0]) return;               /* the first reason is the real one */
   va_start(ap, fmt);
   vsnprintf(exit_why, sizeof exit_why, fmt, ap);
   va_end(ap);
   exit_bad = bad;
}

static void on_quit_signal(int sig) { quit_sig = sig; }

static const char *fe_cfg = "fe.cfg";

/* ------------------------------------------------------------------ */
static void trim(char *s) { size_t n = strlen(s); while (n && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ')) s[--n] = 0; }

static int exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

/* 0.2: the ROM folder is "rompath=" in vantage.cfg (default "roms"),
   so the menu looks where the emulator loads from */
static char rom_dir[256] = "roms";
static void read_rom_dir(void)
{
   FILE *f = fopen("vantage.cfg", "r");
   char line[512];
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char *v = line;
      while (*v == ' ' || *v == '\t') v++;
      if (strncasecmp(v, "rompath", 7)) continue;
      v += 7;
      while (*v == ' ' || *v == '\t') v++;
      if (*v++ != '=') continue;
      while (*v == ' ' || *v == '\t') v++;
      trim(v);
      if (*v) snprintf(rom_dir, sizeof rom_dir, "%s", v);
   }
   fclose(f);
}

static int roms_present(const char *name)
{
   char p[600];
   snprintf(p, sizeof p, "%s/%s.zip", rom_dir, name); if (exists(p)) return 1;
   snprintf(p, sizeof p, "%s/%s", rom_dir, name);     if (exists(p)) return 1;
   return 0;
}

static void load_catalogue(void)
{
   FILE *f = fopen("vantage-games.txt", "r");
   char line[512];
   if (!f) return;
   while (fgets(line, sizeof line, f) && ngames < MAXG) {
      char *fld[8] = {0}; int n = 0; char *p = line;
      GAME *g = &games[ngames];
      trim(line);
      if (!line[0] || line[0] == '#') continue;
      while (n < 8) { fld[n++] = p; p = strchr(p, '|'); if (!p) break; *p++ = 0; }
      memset(g, 0, sizeof *g);
      g->kind = fld[0][0];
      if (g->kind == 'S' && n >= 7) {
         snprintf(g->name, sizeof g->name, "%s", fld[1]);
         snprintf(g->desc, sizeof g->desc, "%s", fld[2]);
         snprintf(g->orig, sizeof g->orig, "%s", fld[2]);
         snprintf(g->parent, sizeof g->parent, "%s", fld[3]);
         g->cpus = atoi(fld[4]); g->origrot = atoi(fld[5]);
         snprintf(g->note, sizeof g->note, "%s", fld[6]);
         g->have = roms_present(g->name) || (g->parent[0] && roms_present(g->parent));
         ngames++;
      } else if (g->kind == 'R' && n >= 3) {
         snprintf(g->family, sizeof g->family, "%s", fld[1]);
         snprintf(g->desc, sizeof g->desc, "%s", fld[2]);
         if (n >= 4) snprintf(g->note, sizeof g->note, "%s", fld[3]);
         ngames++;
      }
   }
   fclose(f);
}

static GOPT *getopt_for(const char *name, int create)
{
   int i;
   for (i = 0; i < ngopts; i++) if (!strcmp(gopts[i].name, name)) return &gopts[i];
   if (!create || ngopts >= MAXG) return NULL;
   memset(&gopts[ngopts], 0, sizeof(GOPT));
   snprintf(gopts[ngopts].name, sizeof gopts[ngopts].name, "%s", name);
   gopts[ngopts].scan = gopts[ngopts].fskip = gopts[ngopts].smooth = -1;
   gopts[ngopts].joy = gopts[ngopts].assist = -1;
   gopts[ngopts].speed = 100;
   return &gopts[ngopts++];
}

static void load_cfg(void)
{
   FILE *f = fopen(fe_cfg, "r");
   char line[256];
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char k[64], v[128];
      trim(line);
      if (sscanf(line, "rotdisplay=%d", &set_rotdisplay) == 1) continue;
      if (sscanf(line, "hidemissing=%d", &set_hidemissing) == 1) continue;
      if (sscanf(line, "pixelperfect=%d", &set_pixelperfect) == 1) continue;
      if (sscanf(line, "kiosk=%d", &set_kiosk) == 1) continue;
      if (sscanf(line, "scanlines=%d", &set_scanall) == 1) continue;
      if (sscanf(line, "attractsound=%d", &set_attractall) == 1) continue;
      if (sscanf(line, "saver=%d", &set_saver) == 1) continue;
      if (sscanf(line, "hidelaunch=%d", &set_hidelaunch) == 1) continue;
      if (sscanf(line, "assistscale=%d", &set_assistscale) == 1) continue;
      if (sscanf(line, "saverstyle=%d", &set_saverstyle) == 1) continue;
      if (sscanf(line, "snapmode=%d", &set_autosnaps) == 1) { set_snapmode_seen = 1; continue; }
      if (!set_snapmode_seen && sscanf(line, "autosnaps=%d", &set_autosnaps) == 1) { set_autosnaps = set_autosnaps ? 3 : 0; continue; }  /* r8 */
      if (sscanf(line, "font=%255s", set_font_bold) == 1) continue;
      if (sscanf(line, "fontregular=%255s", set_font_reg) == 1) continue;
      if (sscanf(line, "autostart=%31s", set_autostart) == 1) continue;
      if (sscanf(line, "lastgame=%31s", set_lastgame) == 1) continue;
      if (sscanf(line, "title %63s %127[^\n]", k, v) == 2) {   /* r33: the name shown in the menu */
         int i;
         for (i = 0; i < ngames; i++)
            if (games[i].kind == 'S' && !strcmp(games[i].name, k)) snprintf(games[i].desc, sizeof games[i].desc, "%s", v);
         continue;
      }
      if (sscanf(line, "game %63s %127[^\n]", k, v) == 2) {
         GOPT *o = getopt_for(k, 1);
         if (o) { o->speed = 100; o->joy = o->assist = o->asnd = -1;
                  sscanf(v, "%d %d %d %d %d %d %d %d %d", &o->orient, &o->scan, &o->fskip, &o->smooth, &o->speed, &o->joy, &o->assist, &o->asnd, &o->swap12); }
      }
   }
   fclose(f);
   if (!set_assistscale) {          /* r24: r23 saved turn assist in frames: 8 frames = 20 */
      int i;
      for (i = 0; i < ngopts; i++)
         if (gopts[i].assist > 0) { gopts[i].assist = (gopts[i].assist * 5 + 1) / 2; if (gopts[i].assist > 50) gopts[i].assist = 50; }
      set_assistscale = 1;
   }
   if (!strcmp(set_autostart, "-")) set_autostart[0] = 0;
   if (set_autosnaps < 0 || set_autosnaps > 3) set_autosnaps = 3;
}

static void save_cfg(void)
{
   FILE *f = fopen(fe_cfg, "w");
   int i;
   if (!f) return;
   fprintf(f, "# VAntAGE frontend settings\nrotdisplay=%d\nhidemissing=%d\npixelperfect=%d\nsnapmode=%d\nfont=%s\nfontregular=%s\nautostart=%s\nlastgame=%s\n",
           set_rotdisplay, set_hidemissing, set_pixelperfect, set_autosnaps, set_font_bold, set_font_reg, set_autostart[0] ? set_autostart : "-",
           set_lastgame[0] ? set_lastgame : "-");
   fprintf(f, "scanlines=%d\nsaver=%d\nsaverstyle=%d\nhidelaunch=%d\nassistscale=1\nattractsound=%d\nkiosk=%d\n", set_scanall, set_saver, set_saverstyle, set_hidelaunch, set_attractall, set_kiosk);
   for (i = 0; i < ngopts; i++)
      fprintf(f, "game %s %d %d %d %d %d %d %d %d %d\n", gopts[i].name, gopts[i].orient, gopts[i].scan, gopts[i].fskip, gopts[i].smooth, gopts[i].speed,
              gopts[i].joy, gopts[i].assist, gopts[i].asnd, gopts[i].swap12);
   for (i = 0; i < ngames; i++)          /* r33: games renamed in the menu */
      if (games[i].kind == 'S' && strcmp(games[i].desc, games[i].orig)) fprintf(f, "title %s %s\n", games[i].name, games[i].desc);
   fclose(f);
}

enum { A_NONE, A_UP, A_DOWN, A_LEFT, A_RIGHT, A_OK, A_OPT, A_TAB, A_MENU, A_BACK,
       A_CHAR, A_DEL, A_SAVE,      /* r33: typing on a keyboard while renaming a game */
       A_REDRAW };                 /* 0.3: nothing to do but draw the screen again */
static int text_mode;            /* r33: set while the rename screen is up */
static char text_char;           /* the character typed, with A_CHAR */

/* r33: a key typed on a keyboard, as a character (US layout), or 0 */
static char key_char(SDL_Keycode k, Uint16 mod)
{
   static const char plain[] = "1234567890-=[]\\;',./`", shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
   const char *p;
   int shift = (mod & KMOD_SHIFT) != 0;
   if (k >= SDLK_a && k <= SDLK_z) return (char)((shift ^ ((mod & KMOD_CAPS) != 0)) ? 'A' + (k - SDLK_a) : k);
   if (k == SDLK_SPACE) return ' ';
   if (k > 0 && k < 128 && (p = strchr(plain, (int)k)) != NULL) return shift ? shifted[p - plain] : (char)k;
   return 0;
}

/* ---- r16: joystick buttons, set with System > Configure joystick and kept
        in joystick.cfg (SDL button numbers; the emulator reads the same file,
        so the setup applies to the menu and to every game).  Without the
        file the old fixed layout is used. ---- */
/* r25: plus a SHIFT (hotkey) button, as on an I-PAC or in EmulationStation:
   hold SHIFT and press another button for a second function.  SHIFT's own
   function (normally START) happens when it's let go without a combo. */
enum { J_B1, J_B2, J_B3, J_START, J_COIN, J_EXIT, J_PAUSE, J_VMENU,
       J_HOT, J_SEXIT, J_SPAUSE, J_SVMENU, J_SCOIN, J_SRESET, J_SSHOT, J_N };
static const char *jname[J_N] = { "button1", "button2", "button3", "start", "coin", "exit", "pause", "vmenu",
   "hotkey", "shift_exit", "shift_pause", "shift_vmenu", "shift_coin", "shift_reset", "shift_screenshot" };
static const char *jlabel[J_N] = {
   "BUTTON 1   (fire  -  play / select in the menu)",
   "BUTTON 2   (jump  -  game options / back)",
   "BUTTON 3",
   "START   (1P start  -  next tab)",
   "COIN   (insert coin  -  previous tab)",
   "EXIT / MENU   (leave the game  -  System menu)",
   "PAUSE",
   "VANTAGE MENU   (the in-game Tab menu)",
   "SHIFT   (hold it, then press one below  -  START is usual)",
   "   SHIFT +  exit game  /  System menu",
   "   SHIFT +  pause",
   "   SHIFT +  VAntAGE menu",
   "   SHIFT +  insert coin",
   "   SHIFT +  reset game",
   "   SHIFT +  screenshot" };
static const char *jshort[J_N] = { "BUTTON 1", "BUTTON 2", "BUTTON 3", "START", "COIN", "EXIT", "PAUSE", "VANTAGE MENU",
   "SHIFT", "exit game", "pause", "VAntAGE menu", "insert coin", "reset game", "screenshot" };
static int jbtn[J_N];
static int jcfg;                /* 1 when joystick.cfg was found */

static int jlock[J_N];          /* r27: shifted functions locked out (System > SHIFT functions) */

static void jcfg_load(void)
{
   FILE *f = fopen("joystick.cfg", "r");
   char line[128];
   int i;
   for (i = 0; i < J_N; i++) { jbtn[i] = -1; jlock[i] = 0; }
   jcfg = 0;
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char key[32];
      int v;
      if (line[0] == '#') continue;
      if (sscanf(line, " %31[a-z0-9_] = %d", key, &v) != 2) continue;
      for (i = 0; i < J_N; i++) if (!strcmp(key, jname[i])) jbtn[i] = v;
      if (!strncmp(key, "lock_", 5))
         for (i = J_SEXIT; i < J_N; i++) if (!strcmp(key + 5, jname[i] + 6)) jlock[i] = v != 0;
   }
   fclose(f);
   /* r27, as the emulator does: a file with no button set is ignored; SHIFT
      unset is START and SHIFT + exit unset is COIN, so the pad can always get
      out (System > SHIFT functions can lock the combo) */
   for (i = 0; i < J_HOT; i++) if (jbtn[i] >= 0) jcfg = 1;
   if (!jcfg) { for (i = 0; i < J_N; i++) jbtn[i] = -1; return; }
   if (jbtn[J_HOT] < 0) jbtn[J_HOT] = jbtn[J_START];
   if (jbtn[J_SEXIT] < 0 && jbtn[J_HOT] >= 0 && jbtn[J_COIN] >= 0 && jbtn[J_COIN] != jbtn[J_HOT]) {
      int clash = 0;
      for (i = J_SEXIT; i < J_N; i++) if (jbtn[i] == jbtn[J_COIN]) clash = 1;
      if (!clash) jbtn[J_SEXIT] = jbtn[J_COIN];
   }
}
static int jcfg_save(void)
{
   FILE *f = fopen("joystick.cfg.tmp", "w");
   int i;
   if (!f) return 0;
   fprintf(f, "# VAntAGE joystick buttons, set in the game menu (System > Configure joystick).\n"
              "# SDL button numbers, counted from 0; -1 = not used.  Directions come from\n"
              "# the stick or d-pad.  Used by the menu and by every game (stick 1 = player 1,\n"
              "# stick 2 = player 2), unless a game has its own setup in keys/<game>.joy.\n"
              "# hotkey = SHIFT: hold it and press a shift_ button for that function instead;\n"
              "# SHIFT's own function (e.g. start) happens when it's let go without a combo.\n");
   for (i = 0; i < J_N; i++) fprintf(f, "%s=%d\n", jname[i], jbtn[i]);
   fprintf(f, "# lock_<function>=1 turns that SHIFT function off (System > SHIFT functions)\n");
   for (i = J_SEXIT; i < J_N; i++) fprintf(f, "lock_%s=%d\n", jname[i] + 6, jlock[i]);
   if (fclose(f) != 0) { unlink("joystick.cfg.tmp"); return 0; }
   return rename("joystick.cfg.tmp", "joystick.cfg") == 0;
}

/* r25: with SHIFT held, a pad button as a menu action: -1 when it has no
   shifted function (then it does its usual one) */
/* r27: the SHIFT button; without joystick.cfg, the old layout's START (9) */
static int hot_btn(void) { return jcfg ? jbtn[J_HOT] : 9; }

static int jshift_action(int b)
{
   int k;
   if (!jcfg) return b == 8 ? A_MENU : -1;      /* r27: no setup yet: START + COIN (9 + 8) = System menu */
   if (jbtn[J_HOT] < 0 || b == jbtn[J_HOT]) return -1;
   for (k = J_SEXIT; k < J_N; k++) {
      if (jlock[k] || jbtn[k] < 0 || b != jbtn[k]) continue;
      if (k == J_SEXIT) return A_MENU;
      if (k == J_SCOIN) return A_BACK;
      return A_NONE;                             /* in-game only */
   }
   return -1;
}

/* a pad button as a menu action */
static int jbutton_action(int b)
{
   if (!jcfg)                       /* r15 layout */
      switch (b) {
      case 0: return A_OK;
      case 1: return A_OPT;
      case 6: case 8: return A_BACK;   /* select / back */
      case 7: case 9: return A_TAB;    /* start */
      case 10: return A_MENU;
      default: return A_OK;
      }
   if (b == jbtn[J_B1]) return A_OK;
   if (b == jbtn[J_B2]) return A_OPT;
   if (b == jbtn[J_START]) return A_TAB;
   if (b == jbtn[J_COIN]) return A_BACK;
   if (b == jbtn[J_EXIT]) return A_MENU;
   {  /* r26: a menu function left without a button falls back to the old fixed
         layout (button 0 select, 1 options/back, 9 next tab, 8 previous tab,
         10 System menu), if that button isn't used for something else, so a
         setup with BUTTON 1 skipped can't lock the pad out of the menu */
      int k, taken = 0;
      for (k = 0; k < J_N; k++) if (jbtn[k] == b) taken = 1;
      if (!taken) {
         if (jbtn[J_B1] < 0 && b == 0) return A_OK;
         if (jbtn[J_B2] < 0 && b == 1) return A_OPT;
         if (jbtn[J_START] < 0 && b == 9) return A_TAB;
         if (jbtn[J_COIN] < 0 && b == 8) return A_BACK;
         if (jbtn[J_EXIT] < 0 && jbtn[J_SEXIT] < 0 && b == 10) return A_MENU;
      }
   }
   return A_NONE;
}

static int vcfg_get(const char *key, char *out, size_t n);
/* 0.4: the trackball settings, as the emulator reads them */
static int tb_on = 1, tb_speed = 100;
static void tball_read(void)          /* read again at most every 2 s, not on every motion event */
{
   static Uint32 last;
   static int once;
   char v[16];
   if (once && SDL_GetTicks() - last < 2000) return;
   once = 1;
   last = SDL_GetTicks();
   tb_on = !vcfg_get("trackball", v, sizeof v) || !*v || !strcasecmp(v, "yes") || !strcasecmp(v, "on") || !strcmp(v, "1");
   tb_speed = vcfg_get("tballspeed", v, sizeof v) ? atoi(v) : 100;
   if (tb_speed < 25 || tb_speed > 400) tb_speed = 100;
}

static int tball_on(void) { tball_read(); return tb_on; }
static int tball_speed(void) { tball_read(); return tb_speed; }

static int key_action(SDL_Keycode k)
{
   switch (k) {
   case SDLK_UP: case SDLK_r: return A_UP;
   case SDLK_DOWN: case SDLK_f: return A_DOWN;
   case SDLK_LEFT: case SDLK_d: case SDLK_PAGEUP: return A_LEFT;
   case SDLK_RIGHT: case SDLK_g: case SDLK_PAGEDOWN: return A_RIGHT;
   case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_LCTRL: case SDLK_a: return A_OK;
   case SDLK_LALT: case SDLK_SPACE: case SDLK_s: return A_OPT;
   case SDLK_1: case SDLK_TAB: return A_TAB;
   case SDLK_ESCAPE: case SDLK_q: return A_MENU;
   case SDLK_BACKSPACE: case SDLK_LSHIFT: case SDLK_5: return A_BACK;
   default: return A_NONE;
   }
}

/* Some USB pads (e.g. the Gravis GamePad Pro USB, axes 0..255) read as 0 -
   full up/left - until they send their first report, which they only do when
   something on the pad changes. Directions from a pad are used only after
   that pad has reported something, so a stale value can't scroll the menu. */

static void joy_mark_live(SDL_JoystickID id, Uint32 when)
{
   int i;
   for (i = 0; i < njoys; i++)
      /* SDL replays the kernel's initial (stale) axis values as events right
         after the pad is opened; only input arriving later counts */
      if (SDL_JoystickInstanceID(joys[i]) == id && when + ticks_base - joyopened[i] > 750) joylive[i] = 1;   /* event times: SDL's clock */
}

static void joylive_button(SDL_JoystickID id)
{
   int i;
   for (i = 0; i < njoys; i++) if (SDL_JoystickInstanceID(joys[i]) == id) joylive[i] = 1;
}

static int joy_direction(void)
{
   int i;
   for (i = 0; i < njoys; i++) {
      SDL_Joystick *j = joys[i];
      if (!joylive[i]) {
         /* a stick resting near the centre is trustworthy straight away */
         int ax = SDL_JoystickNumAxes(j) > 0 ? SDL_JoystickGetAxis(j, 0) : 0;
         int ay = SDL_JoystickNumAxes(j) > 1 ? SDL_JoystickGetAxis(j, 1) : 0;
         if (ax > -16000 && ax < 16000 && ay > -16000 && ay < 16000) joylive[i] = 1;
         else continue;
      }
      if (SDL_JoystickNumHats(j) > 0) {
         Uint8 h = SDL_JoystickGetHat(j, 0);
         if (h & SDL_HAT_UP) return A_UP;
         if (h & SDL_HAT_DOWN) return A_DOWN;
         if (h & SDL_HAT_LEFT) return A_LEFT;
         if (h & SDL_HAT_RIGHT) return A_RIGHT;
      }
      if (SDL_JoystickNumAxes(j) > 1) {
         int ax = SDL_JoystickGetAxis(j, 0), ay = SDL_JoystickGetAxis(j, 1);
         if (ay < -16000) return A_UP;
         if (ay > 16000) return A_DOWN;
         if (ax < -16000) return A_LEFT;
         if (ax > 16000) return A_RIGHT;
      }
   }
   return A_NONE;
}

static int hk_down, hk_used;    /* r25: SHIFT held, and whether a combo was used */
/* 0.3: Up + Coin saves the screen to capture/, in either order.
   - Up first: Up has already moved the selection, so those moves are undone
     first (cap_undo Downs) and the screen is read once that is drawn.
   - Coin first: Coin on its own waits COIN_WAIT ms for Up before it does its
     usual job (back), so holding Coin and then pressing Up captures too.
   The screen is read from the menu's canvas, which keeps the last frame. */
#define COIN_WAIT 600
static int cap_pending, cap_undo, up_moves;
static Uint32 coin_wait;        /* when a lone Coin was pressed, 0 = none */
static int coin_button(int b) { return jcfg ? b == jbtn[J_COIN] : (b == 6 || b == 8); }
static void say(int err, const char *fmt, ...);
static void capture_now(void)
{
   unsigned char *px = malloc((size_t)W * H * 3);
   char fn[300];
   cap_pending = 0;
   vt_capture_name(fn, sizeof fn, "menu");
   SDL_SetRenderTarget(ren, target);
   if (px && SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_RGB24, px, W * 3) == 0 && vt_write_png(fn, px, W, H, W * 3)) {
      mlog("screen capture saved: %s", fn);
      say(0, "Screen saved: %s", fn);
   } else {
      mlog("screen capture failed: %s", SDL_GetError());
      say(1, "Couldn't save the screen to capture/");
   }
   SDL_SetRenderTarget(ren, NULL);
   free(px);
}

static int wait_action(void)
{
   static Uint32 held_since, last_rep;
   static int held = A_NONE;
   SDL_Event e;
   if (quit_sig) { running = 0; return A_MENU; }   /* r35: SIGINT/SIGTERM/SIGHUP */
   {  /* test hook: VANTAGE_FE_KEYS="U,D,L,R,O,P,T,M,B,Z" scripted actions (Z waits) */
      static const char *ks; static int init;
      if (!init) { ks = getenv("VANTAGE_FE_KEYS"); init = 1; }
      if (ks) {
         static const char map[] = " UDLROPTMB";
         char c = *ks;
         const char *m;
         if (!c) { set_exit_why(0, "test key script finished"); running = 0; return A_MENU; }
         ks++; if (*ks == ',') ks++;
         if (c == 'Z') { SDL_Delay(250); return A_NONE; }   /* wait */
         m = strchr(map, c);
         return m ? (int)(m - map) : A_NONE;
      }
   }
   {  /* test hook: VANTAGE_FE_JOYEV="d9,d0,u0,u9" - pad button down/up events, 200 ms apart */
      static const char *je; static int init; static Uint32 next;
      if (!init) { je = getenv("VANTAGE_FE_JOYEV"); init = 1; next = SDL_GetTicks() + 1500; }
      if (je && *je && SDL_GetTicks() >= next) {
         SDL_Event u; memset(&u, 0, sizeof u);
         u.type = *je == 'u' ? SDL_JOYBUTTONUP : SDL_JOYBUTTONDOWN;
         u.jbutton.button = (Uint8)atoi(je + 1);
         SDL_PushEvent(&u);
         while (*je && *je != ',') je++;
         if (*je == ',') je++;
         next = SDL_GetTicks() + 200;
      }
   }
   for (;;) {
      if (cap_undo > 0) { cap_undo--; return A_DOWN; }   /* 0.3: back to where Up was pressed */
      if (cap_pending) { capture_now(); return A_REDRAW; }   /* the screen as drawn, then show the note */
      while (SDL_PollEvent(&e)) {
         switch (e.type) {
         case SDL_QUIT: set_exit_why(1, "SDL asked the menu to quit (SDL_QUIT event)"); running = 0; return A_MENU;
         case SDL_KEYDOWN:
            if (text_mode) {               /* r33: typing a game's name */
               SDL_Keycode k = e.key.keysym.sym;
               char c;
               if (k == SDLK_BACKSPACE) { held = A_NONE; return A_DEL; }
               if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return A_SAVE;
               if (k == SDLK_ESCAPE) return A_MENU;
               if (k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT &&
                   (c = key_char(k, e.key.keysym.mod)) != 0) { held = A_NONE; text_char = c; return A_CHAR; }
            }
            if (!e.key.repeat) { int a = key_action(e.key.keysym.sym); if (a) { held = (a <= A_RIGHT) ? a : A_NONE; held_since = last_rep = SDL_GetTicks(); return a; } }
            break;
         case SDL_KEYUP: held = joyheld; break;
         case SDL_MOUSEMOTION: {           /* 0.4: a trackball browses: a notch per 40 counts down, 80 across */
            static int ax, ay;
            if (!tball_on()) break;
            ax += e.motion.xrel * tball_speed() / 100;
            ay += e.motion.yrel * tball_speed() / 100;
            if (ay >= 40) { ay = 0; ax = 0; return A_DOWN; }
            if (ay <= -40) { ay = 0; ax = 0; return A_UP; }
            if (ax >= 80) { ax = 0; ay = 0; return A_RIGHT; }
            if (ax <= -80) { ax = 0; ay = 0; return A_LEFT; }
            break;
         }
         case SDL_MOUSEBUTTONDOWN:         /* its button: left plays (like B1), right is options (B2) */
            if (!tball_on() || text_mode) break;
            if (e.button.button == SDL_BUTTON_LEFT) return A_OK;
            if (e.button.button == SDL_BUTTON_RIGHT) return A_OPT;
            break;
         case SDL_JOYHATMOTION:
         case SDL_JOYAXISMOTION:
            joy_mark_live(e.type == SDL_JOYHATMOTION ? e.jhat.which : e.jaxis.which, e.common.timestamp);
            break;
         case SDL_JOYBUTTONDOWN:
            joylive_button(e.jbutton.which);
            if (coin_button(e.jbutton.button) && !text_mode && !hk_down) {   /* 0.3: Up + Coin = screen capture */
               if (joy_direction() == A_UP) {
                  cap_undo = up_moves;
                  up_moves = 0;
                  cap_pending = 1;
                  held = A_NONE;
                  joyheld = A_UP;          /* this Up is used up: nothing more until it's let go */
                  break;
               }
               coin_wait = SDL_GetTicks() | 1;   /* on its own: wait a moment for Up */
               break;
            }
            if (hot_btn() >= 0 && e.jbutton.button == hot_btn()) {   /* r25: SHIFT */
               hk_down = 1; hk_used = 0;
               break;
            }
            if (hk_down && !getenv("VANTAGE_FE_JOYEV")) {   /* r26: only if SHIFT really is still held */
               int k, really = 0;
               for (k = 0; k < njoys; k++)
                  if (hot_btn() < SDL_JoystickNumButtons(joys[k]) && SDL_JoystickGetButton(joys[k], hot_btn())) really = 1;
               if (!really) hk_down = 0;            /* its release was missed */
            }
            if (hk_down) {
               int sa = jshift_action(e.jbutton.button);
               if (sa >= 0) { hk_used = 1; if (sa != A_NONE) return sa; break; }
            }
            {
               int a = jbutton_action(e.jbutton.button);
               if (a != A_NONE) return a;
            }
            break;
         case SDL_JOYBUTTONUP:
            if (coin_wait && coin_button(e.jbutton.button)) {   /* 0.3: a lone Coin tap - its usual job now */
               int a = jbutton_action(e.jbutton.button);
               coin_wait = 0;
               if (a != A_NONE) return a;
               break;
            }
            if (hk_down && e.jbutton.button == hot_btn()) {
               int a;
               hk_down = 0;
               if (!hk_used && (a = jbutton_action(e.jbutton.button)) != A_NONE) return a;   /* a tap: its own function */
            }
            break;
         case SDL_JOYDEVICEADDED: {       /* also sent at startup for pads already open */
            SDL_Joystick *j = SDL_JoystickOpen(e.jdevice.which);
            int i, dup = 0;
            for (i = 0; i < njoys; i++) if (joys[i] == j) dup = 1;
            if (j && !dup && njoys < 4) { joys[njoys] = j; joylive[njoys] = 0; joyopened[njoys] = SDL_GetTicks(); njoys++; }
            else if (j && dup) SDL_JoystickClose(j);  /* drop the extra reference */
            break;
         }
         }
      }
      {  /* stick / d-pad, polled from pads that have reported at least once */
         int d = joy_direction();
         if (coin_wait) {                  /* 0.3: Coin held, waiting for Up */
            if (d == A_UP) {
               coin_wait = 0;
               cap_pending = 1;
               held = A_NONE;
               joyheld = A_UP;             /* this Up doesn't move anything */
               return A_REDRAW;
            }
            if (SDL_GetTicks() - coin_wait >= COIN_WAIT) {   /* no Up: Coin does its usual job */
               int a = jbutton_action(jcfg ? jbtn[J_COIN] : 8);
               coin_wait = 0;
               if (a != A_NONE) return a;
            }
         }
         if (d != joyheld) {
            joyheld = d;
            held = d;
            up_moves = d == A_UP ? 1 : 0;
            if (d) { held_since = last_rep = SDL_GetTicks(); return d; }
         }
      }
      if (held) {
         Uint32 t = SDL_GetTicks();
         if (t - held_since > 350 && t - last_rep > 70) { last_rep = t; if (held == A_UP && joyheld == A_UP) up_moves++; return held; }
      }
      return A_NONE;
   }
}

/* ------------------------------------------------------------------ */
/* text: SDL2_ttf when present (dlopen), else VAntAGE's 8x8 font       */
/* ------------------------------------------------------------------ */
typedef struct _TTF_Font TTF_Font;
static int (*pTTF_Init)(void);
static TTF_Font *(*pTTF_OpenFont)(const char *, int);
static void (*pTTF_CloseFont)(TTF_Font *);
static SDL_Surface *(*pTTF_RenderUTF8_Blended)(TTF_Font *, const char *, SDL_Color);
static int (*pTTF_SizeUTF8)(TTF_Font *, const char *, int *, int *);
static void *ttf_lib;

enum { F_HUGE, F_BIG, F_MED, F_SMALL, F_TINY, NFONTS };
static TTF_Font *fonts[NFONTS];
static int fontpx[NFONTS];
static int use_ttf;
static unsigned char bmfont[2048];
static SDL_Texture *bmtex;
static int fast_anim;           /* test runs: no animation */

static void ttf_load(void)
{
   static const char *libs[] = { "libSDL2_ttf-2.0.so.0", "libSDL2_ttf.so", NULL };
   int i;
   if (ttf_lib) return;
   for (i = 0; libs[i] && !ttf_lib; i++) ttf_lib = dlopen(libs[i], RTLD_NOW);
   if (!ttf_lib) return;
   pTTF_Init = (int (*)(void))dlsym(ttf_lib, "TTF_Init");
   pTTF_OpenFont = (TTF_Font *(*)(const char *, int))dlsym(ttf_lib, "TTF_OpenFont");
   pTTF_CloseFont = (void (*)(TTF_Font *))dlsym(ttf_lib, "TTF_CloseFont");
   pTTF_RenderUTF8_Blended = (SDL_Surface *(*)(TTF_Font *, const char *, SDL_Color))dlsym(ttf_lib, "TTF_RenderUTF8_Blended");
   pTTF_SizeUTF8 = (int (*)(TTF_Font *, const char *, int *, int *))dlsym(ttf_lib, "TTF_SizeUTF8");
   if (!pTTF_Init || !pTTF_OpenFont || !pTTF_RenderUTF8_Blended || !pTTF_SizeUTF8 || pTTF_Init() < 0) {
      dlclose(ttf_lib); ttf_lib = NULL;
   }
}

/* cache of rendered strings (white; colour and alpha applied when drawn) */
typedef struct { int f; char s[160]; SDL_Texture *t; int w, h; Uint32 used; } TXT;
#define NTXT 400
static TXT txtc[NTXT];
static Uint32 txt_clock;

static void txt_flush(void)
{
   int i;
   for (i = 0; i < NTXT; i++) { if (txtc[i].t) SDL_DestroyTexture(txtc[i].t); txtc[i].t = NULL; txtc[i].s[0] = 0; }
}

static void fonts_open(void)
{
   int i;
   txt_flush();
   for (i = 0; i < NFONTS; i++) { if (fonts[i] && pTTF_CloseFont) pTTF_CloseFont(fonts[i]); fonts[i] = NULL; }
   {  /* sized from the screen height; a portrait screen sizes as a 4:3 one */
      int base = W >= H ? H : W * 4 / 3;
      fontpx[F_HUGE] = base / 10; fontpx[F_BIG] = base / 17; fontpx[F_MED] = base / 25;
      fontpx[F_SMALL] = base / 33; fontpx[F_TINY] = base / 44;
   }
   for (i = 0; i < NFONTS; i++) if (fontpx[i] < 8) fontpx[i] = 8;
   ttf_load();
   use_ttf = 0;
   if (ttf_lib) {
      use_ttf = 1;
      for (i = 0; i < NFONTS; i++) {
         fonts[i] = pTTF_OpenFont(i <= F_MED ? set_font_bold : set_font_reg, fontpx[i]);
         if (!fonts[i]) fonts[i] = pTTF_OpenFont(set_font_bold, fontpx[i]);
         if (!fonts[i]) { use_ttf = 0; break; }
      }
   }
}

static int bm_scale(int f) { int s = fontpx[f] / 8; return s < 1 ? 1 : s; }

static TXT *txt_get(int f, const char *s)
{
   int i, lru = 0;
   SDL_Surface *surf;
   TXT *e;
   txt_clock++;
   for (i = 0; i < NTXT; i++) {
      if (txtc[i].t && txtc[i].f == f && !strcmp(txtc[i].s, s)) { txtc[i].used = txt_clock; return &txtc[i]; }
      if (!txtc[i].t) { lru = i; break; }
      if (txtc[i].used < txtc[lru].used) lru = i;
   }
   e = &txtc[lru];
   if (e->t) SDL_DestroyTexture(e->t);
   e->t = NULL;
   if (!use_ttf || !*s) return NULL;
   {
      SDL_Color white = { 255, 255, 255, 255 };
      surf = pTTF_RenderUTF8_Blended(fonts[f], s, white);
   }
   if (!surf) return NULL;
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
   e->t = SDL_CreateTextureFromSurface(ren, surf);
   e->w = surf->w; e->h = surf->h;
   SDL_FreeSurface(surf);
   if (!e->t) return NULL;
   SDL_SetTextureBlendMode(e->t, SDL_BLENDMODE_BLEND);
   e->f = f;
   snprintf(e->s, sizeof e->s, "%s", s);
   e->used = txt_clock;
   return e;
}

static int text_w(int f, const char *s)
{
   int w = 0, h = 0;
   if (use_ttf) { pTTF_SizeUTF8(fonts[f], s, &w, &h); return w; }
   return (int)strlen(s) * 8 * bm_scale(f);
}

static int text_h(int f) { return use_ttf ? fontpx[f] * 5 / 4 : 8 * bm_scale(f) * 5 / 4 + 1; }

/* draw; align 0 left, 1 centre, 2 right; returns the width */
static int text_draw(int f, const char *s, int x, int y, Uint32 rgb, int alpha, int align, int shadow)
{
   int w = text_w(f, s);
   if (align == 1) x -= w / 2; else if (align == 2) x -= w;
   if (alpha <= 0 || !*s) return w;
   if (use_ttf) {
      TXT *e = txt_get(f, s);
      SDL_Rect d;
      if (!e) return w;
      d.x = x; d.y = y; d.w = e->w; d.h = e->h;
      if (shadow) {
         SDL_Rect sd = d;
         int o = fontpx[f] / 14 + 1;
         sd.x += o; sd.y += o;
         SDL_SetTextureColorMod(e->t, 0, 0, 0);
         SDL_SetTextureAlphaMod(e->t, (Uint8)(alpha * 3 / 5));
         SDL_RenderCopy(ren, e->t, NULL, &sd);
      }
      SDL_SetTextureColorMod(e->t, rgb >> 16, (rgb >> 8) & 255, rgb & 255);
      SDL_SetTextureAlphaMod(e->t, (Uint8)alpha);
      SDL_RenderCopy(ren, e->t, NULL, &d);
   } else if (bmtex) {
      int sc = bm_scale(f), pass;
      for (pass = shadow ? 0 : 1; pass < 2; pass++) {
         const unsigned char *p = (const unsigned char *)s;
         int cx = x + (pass ? 0 : sc), cy = y + (pass ? 0 : sc);
         if (pass) SDL_SetTextureColorMod(bmtex, rgb >> 16, (rgb >> 8) & 255, rgb & 255);
         else SDL_SetTextureColorMod(bmtex, 0, 0, 0);
         SDL_SetTextureAlphaMod(bmtex, (Uint8)(pass ? alpha : alpha * 3 / 5));
         for (; *p; p++, cx += 8 * sc) {
            unsigned c = *p;
            SDL_Rect src = { (int)(c % 16) * 8, (int)(c / 16) * 8, 8, 8 }, dst = { cx, cy, 8 * sc, 8 * sc };
            if (c >= 0x80) { src.x = ('?' % 16) * 8; src.y = ('?' / 16) * 8; }
            SDL_RenderCopy(ren, bmtex, &src, &dst);
         }
      }
   }
   return w;
}

/* shorten to fit maxw, ending in an ellipsis */
static void text_fit(int f, const char *s, int maxw, char *out, size_t outsz)
{
   size_t n;
   snprintf(out, outsz, "%s", s);
   if (text_w(f, out) <= maxw) return;
   n = strlen(out);
   while (n > 1) {
      n--;
      while (n > 1 && (out[n] & 0xc0) == 0x80) n--;      /* keep UTF-8 whole */
      out[n] = 0;
      {
         char tmp[300];
         snprintf(tmp, sizeof tmp, "%s%s", out, use_ttf ? "\xe2\x80\xa6" : "...");
         if (text_w(f, tmp) <= maxw) { snprintf(out, outsz, "%s", tmp); return; }
      }
   }
}

/* word-wrapped text; returns the height used */
/* (r32: alpha < 0 only measures - returns the height it would take) */
static int text_wrap(int f, const char *s, int x, int y, int maxw, int maxlines, Uint32 rgb, int alpha)
{
   char line[460], word[160];
   int lines = 0, lh = text_h(f);
   line[0] = 0;
   while (*s && lines < maxlines) {
      int n = 0;
      char trial[460];
      while (*s == ' ') s++;
      while (s[n] && s[n] != ' ' && n < (int)sizeof word - 1) n++;
      if (!n) break;
      memcpy(word, s, n); word[n] = 0;
      snprintf(trial, sizeof trial, "%s%s%s", line, line[0] ? " " : "", word);
      if (line[0] && text_w(f, trial) > maxw) {
         if (lines == maxlines - 1) {
            char fit[300];
            text_fit(f, trial, maxw, fit, sizeof fit);
            if (alpha >= 0) text_draw(f, fit, x, y + lines * lh, rgb, alpha, 0, 0);
            return (lines + 1) * lh;
         }
         if (alpha >= 0) text_draw(f, line, x, y + lines * lh, rgb, alpha, 0, 0);
         lines++;
         snprintf(line, sizeof line, "%s", word);
      } else
         snprintf(line, sizeof line, "%s", trial);
      s += n;
   }
   if (line[0] && lines < maxlines) { if (alpha >= 0) text_draw(f, line, x, y + lines * lh, rgb, alpha, 0, 0); lines++; }
   return lines * lh;
}

/* ------------------------------------------------------------------ */
/* screenshots                                                         */
/* ------------------------------------------------------------------ */
static unsigned char *load_ppm(const char *path, int *w, int *h)
{
   FILE *f = fopen(path, "rb");
   char magic[3] = { 0 };
   int maxv, c;
   unsigned char *px;
   if (!f) return NULL;
   if (fscanf(f, "%2s", magic) != 1 || strcmp(magic, "P6")) { fclose(f); return NULL; }
   if (fscanf(f, "%d %d %d", w, h, &maxv) != 3 || *w <= 0 || *h <= 0 || *w > 4096 || *h > 4096 || maxv != 255) { fclose(f); return NULL; }
   c = fgetc(f); (void)c;
   px = malloc((size_t)*w * *h * 3);
   if (px && fread(px, 3, (size_t)*w * *h, f) != (size_t)*w * *h) { free(px); px = NULL; }
   fclose(f);
   return px;
}

/* 256-colour RLE PCX, as VAntAGE writes with F12 */
static unsigned char *load_pcx(const char *path, int *w, int *h)
{
   FILE *f = fopen(path, "rb");
   unsigned char hdr[128], pal[769], *idx, *px;
   long size;
   int bpl, x, y, i;
   if (!f) return NULL;
   if (fread(hdr, 1, 128, f) != 128 || hdr[0] != 10 || hdr[3] != 8) { fclose(f); return NULL; }
   *w = (hdr[8] | hdr[9] << 8) - (hdr[4] | hdr[5] << 8) + 1;
   *h = (hdr[10] | hdr[11] << 8) - (hdr[6] | hdr[7] << 8) + 1;
   bpl = hdr[66] | hdr[67] << 8;
   if (*w <= 0 || *h <= 0 || *w > 4096 || *h > 4096 || bpl < *w) { fclose(f); return NULL; }
   fseek(f, 0, SEEK_END); size = ftell(f);
   fseek(f, size - 769, SEEK_SET);
   if (fread(pal, 1, 769, f) != 769 || pal[0] != 12) { fclose(f); return NULL; }
   fseek(f, 128, SEEK_SET);
   idx = malloc((size_t)bpl * *h);
   if (!idx) { fclose(f); return NULL; }
   for (i = 0; i < bpl * *h;) {
      int c = fgetc(f), n = 1;
      if (c == EOF) break;
      if ((c & 0xc0) == 0xc0) { n = c & 0x3f; c = fgetc(f); if (c == EOF) break; }
      while (n-- && i < bpl * *h) idx[i++] = (unsigned char)c;
   }
   fclose(f);
   px = malloc((size_t)*w * *h * 3);
   if (px)
      for (y = 0; y < *h; y++)
         for (x = 0; x < *w; x++) memcpy(px + ((size_t)y * *w + x) * 3, pal + 1 + idx[y * bpl + x] * 3, 3);
   free(idx);
   return px;
}

/* PNG (downloaded or user-supplied screenshots): a small decoder for the
   common non-interlaced kinds, using zlib; anything else (interlaced PNG,
   JPEG...) goes to SDL2_image if it is installed. */
static unsigned png_u32(const unsigned char *p) { return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static unsigned char *load_png_builtin(const char *path, int *w, int *h)
{
   FILE *f = fopen(path, "rb");
   unsigned char sig[8], hd[8], pal[256 * 3], *idat = NULL, *raw = NULL, *px = NULL;
   size_t idn = 0, idcap = 0, rawn, stride;
   int depth = 0, ctype = 0, inter = 0, chans, bpp, y, x, npal = 0, ok = 0;
   z_stream zs;
   if (!f) return NULL;
   if (fread(sig, 1, 8, f) != 8 || memcmp(sig, "\x89PNG\r\n\x1a\n", 8)) { fclose(f); return NULL; }
   *w = *h = 0;
   while (fread(hd, 1, 8, f) == 8) {
      unsigned len = png_u32(hd);
      if (len > 0x4000000) break;
      if (!memcmp(hd + 4, "IHDR", 4) && len == 13) {
         unsigned char b[13];
         if (fread(b, 1, 13, f) != 13) break;
         *w = (int)png_u32(b); *h = (int)png_u32(b + 4);
         depth = b[8]; ctype = b[9]; inter = b[12];
         len = 0;
      } else if (!memcmp(hd + 4, "PLTE", 4) && len <= sizeof pal) {
         if (fread(pal, 1, len, f) != len) break;
         npal = (int)len / 3;
         len = 0;
      } else if (!memcmp(hd + 4, "IDAT", 4)) {
         if (idn + len > idcap) {
            unsigned char *n;
            idcap = (idn + len) * 2;
            n = realloc(idat, idcap);
            if (!n) break;
            idat = n;
         }
         if (fread(idat + idn, 1, len, f) != len) break;
         idn += len;
         len = 0;
      } else if (!memcmp(hd + 4, "IEND", 4)) { ok = 1; break; }
      if (fseek(f, (long)len + 4, SEEK_CUR) != 0) break;   /* skip data + CRC */
   }
   fclose(f);
   chans = ctype == 2 ? 3 : ctype == 4 ? 2 : ctype == 6 ? 4 : 1;
   if (!ok || !idn || *w <= 0 || *h <= 0 || *w > 4096 || *h > 4096 || inter ||
       !(ctype == 0 || ctype == 2 || ctype == 3 || ctype == 4 || ctype == 6) ||
       !(depth == 1 || depth == 2 || depth == 4 || depth == 8 || depth == 16) ||
       (depth < 8 && ctype != 0 && ctype != 3) || (ctype == 3 && (depth == 16 || !npal))) {
      free(idat);
      return NULL;
   }
   stride = ((size_t)*w * chans * depth + 7) / 8;
   bpp = (chans * depth + 7) / 8;
   rawn = (stride + 1) * (size_t)*h;
   raw = malloc(rawn);
   memset(&zs, 0, sizeof zs);
   if (!raw || inflateInit(&zs) != Z_OK) { free(idat); free(raw); return NULL; }
   zs.next_in = idat; zs.avail_in = (uInt)idn;
   zs.next_out = raw; zs.avail_out = (uInt)rawn;
   x = inflate(&zs, Z_FINISH);
   inflateEnd(&zs);
   free(idat);
   if ((x != Z_STREAM_END && x != Z_BUF_ERROR) || zs.avail_out) { free(raw); return NULL; }
   /* undo the row filters, in place */
   for (y = 0; y < *h; y++) {
      unsigned char *r = raw + y * (stride + 1), *c = r + 1, *p = y ? raw + (y - 1) * (stride + 1) + 1 : NULL;
      size_t i;
      for (i = 0; i < stride; i++) {
         int a = i >= (size_t)bpp ? c[i - bpp] : 0, b = p ? p[i] : 0, cc = p && i >= (size_t)bpp ? p[i - bpp] : 0;
         switch (r[0]) {
         case 1: c[i] = (unsigned char)(c[i] + a); break;
         case 2: c[i] = (unsigned char)(c[i] + b); break;
         case 3: c[i] = (unsigned char)(c[i] + ((a + b) >> 1)); break;
         case 4: {
            int pp = a + b - cc, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - cc);
            c[i] = (unsigned char)(c[i] + (pa <= pb && pa <= pc ? a : pb <= pc ? b : cc));
            break;
         }
         default: break;
         }
      }
   }
   px = malloc((size_t)*w * *h * 3);
   if (px)
      for (y = 0; y < *h; y++) {
         const unsigned char *c = raw + y * (stride + 1) + 1;
         for (x = 0; x < *w; x++) {
            unsigned char *o = px + ((size_t)y * *w + x) * 3;
            int s = depth == 16 ? 2 : 1;        /* 16-bit: use the high byte */
            if (depth < 8) {
               int v = (c[x * depth / 8] >> (8 - depth - (x * depth) % 8)) & ((1 << depth) - 1);
               if (ctype == 3) { if (v >= npal) v = 0; memcpy(o, pal + v * 3, 3); }
               else { v = v * 255 / ((1 << depth) - 1); o[0] = o[1] = o[2] = (unsigned char)v; }
            } else if (ctype == 3) {
               int v = c[x]; if (v >= npal) v = 0; memcpy(o, pal + v * 3, 3);
            } else if (ctype == 0 || ctype == 4) {
               o[0] = o[1] = o[2] = c[x * chans * s];
            } else {
               o[0] = c[x * chans * s]; o[1] = c[(x * chans + 1) * s]; o[2] = c[(x * chans + 2) * s];
            }
         }
      }
   free(raw);
   return px;
}

/* SDL2_image, loaded at run time like SDL2_ttf */
static unsigned char *load_img_sdlimage(const char *path, int *w, int *h)
{
   static void *lib;
   static int tried;
   static SDL_Surface *(*p_IMG_Load)(const char *);
   SDL_Surface *s, *c;
   unsigned char *px = NULL;
   int y;
   if (!tried) {
      tried = 1;
      lib = dlopen("libSDL2_image-2.0.so.0", RTLD_NOW);
      if (lib) *(void **)&p_IMG_Load = dlsym(lib, "IMG_Load");
   }
   if (!p_IMG_Load || !(s = p_IMG_Load(path))) return NULL;
   c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGB24, 0);
   SDL_FreeSurface(s);
   if (!c) return NULL;
   *w = c->w; *h = c->h;
   if (*w > 0 && *h > 0 && *w <= 4096 && *h <= 4096 && (px = malloc((size_t)*w * *h * 3)))
      for (y = 0; y < *h; y++) memcpy(px + (size_t)y * *w * 3, (unsigned char *)c->pixels + y * c->pitch, (size_t)*w * 3);
   SDL_FreeSurface(c);
   return px;
}

static unsigned char *load_image(const char *path, int *w, int *h)
{
   unsigned char *px = load_png_builtin(path, w, h);
   return px ? px : load_img_sdlimage(path, w, h);
}

typedef struct { char name[32]; SDL_Texture *sharp, *blur, *badge; int w, h, state; Uint32 used; } SNAP;  /* state: 1 loaded, 2 none */
#define NSNAP 24
static SNAP snaps[NSNAP];
static Uint32 snap_clock;

static void snaps_flush(void)
{
   int i;
   for (i = 0; i < NSNAP; i++) {
      if (snaps[i].sharp) SDL_DestroyTexture(snaps[i].sharp);
      if (snaps[i].blur) SDL_DestroyTexture(snaps[i].blur);
      if (snaps[i].badge) SDL_DestroyTexture(snaps[i].badge);
      memset(&snaps[i], 0, sizeof snaps[i]);
   }
}

static void snap_forget(const char *name)
{
   int i;
   for (i = 0; i < NSNAP; i++)
      if (snaps[i].state && !strcmp(snaps[i].name, name)) {
         if (snaps[i].sharp) SDL_DestroyTexture(snaps[i].sharp);
         if (snaps[i].blur) SDL_DestroyTexture(snaps[i].blur);
         if (snaps[i].badge) SDL_DestroyTexture(snaps[i].badge);
         memset(&snaps[i], 0, sizeof snaps[i]);
      }
}

/* where VAntAGE saves F12 screenshots: "snap=" in vantage.cfg (default
   "snapshot").  The menu's own pictures are always in snaps/. */
static char snap_dir[256] = "snapshot";

static void read_snap_dir(void)
{
   FILE *f = fopen("vantage.cfg", "r");
   char line[512];
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char *v;
      if (strncmp(line, "snap=", 5)) continue;
      v = line + 5;
      v[strcspn(v, "\r\n")] = 0;
      if (*v) snprintf(snap_dir, sizeof snap_dir, "%s", v);
   }
   fclose(f);
}

/* r23: the joystick defaults in vantage.cfg, to show what "default" means
   in a game's options */
static int vcfg_fourway = 0, vcfg_fourwayall = 0,   /* 0.2: 8-way by default */ vcfg_turnassist = 20;
static int vcfg_scanlines = 0, vcfg_scanlevel = 25;
static int vcfg_attract = 1;                          /* r39 */   /* r36: what "default" scanlines means */
static void read_joy_defaults(void)
{
   FILE *f = fopen("vantage.cfg", "r");
   char line[512];
   int oldframes = 0;
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      int v;
      if (strstr(line, "keep a direction this many frames")) oldframes = 1;   /* r17-r23 file */
      if (!strncmp(line, "fourway=", 8)) vcfg_fourway = !strncmp(line + 8, "yes", 3);
      else if (!strncmp(line, "fourwayall=", 11)) vcfg_fourwayall = !strncmp(line + 11, "yes", 3);
      else if (sscanf(line, "turnassist=%d", &v) == 1) vcfg_turnassist = v;
      else if (!strncmp(line, "scanlines=", 10)) vcfg_scanlines = !strncmp(line + 10, "yes", 3) || atoi(line + 10) > 0;
      else if (sscanf(line, "scanlevel=%d", &v) == 1) vcfg_scanlevel = v;
      else if (!strncmp(line, "attractsound=", 13)) vcfg_attract = !strncmp(line + 13, "yes", 3);
   }
   fclose(f);
   if (oldframes) vcfg_turnassist = (vcfg_turnassist * 5 + 1) / 2;   /* as the emulator converts it */
   if (vcfg_turnassist > 50) vcfg_turnassist = 50;
}
static int listed_fourway(const char *name)
{
   int i;
   for (i = 0; fourway_games[i]; i++) if (!strcmp(fourway_games[i], name)) return 1;
   return 0;
}
static int default_fourway(const char *name) { return vcfg_fourwayall || (vcfg_fourway && listed_fourway(name)); }
static int effective_fourway(const char *name, const GOPT *o) { return o && o->joy >= 0 ? o->joy : default_fourway(name); }

static const char *pic_exts[] = { "png", "jpg", "gif", "webp", "bmp", NULL };   /* downloaded / user pictures */

static int snap_file(const char *name, char *path, size_t n)
{
   int k;
   snprintf(path, n, "%s/%s.pcx", snap_dir, name); if (exists(path)) return 2;
   for (k = 0; pic_exts[k]; k++) { snprintf(path, n, "snaps/%s.%s", name, pic_exts[k]); if (exists(path)) return 3; }
   snprintf(path, n, "snaps/%s.ppm", name);    if (exists(path)) return 1;
   return 0;
}

static SDL_Texture *rgb_texture(const unsigned char *px, int w, int h, const char *quality)
{
   SDL_Texture *t;
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, quality);
   t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STATIC, w, h);
   if (t) SDL_UpdateTexture(t, NULL, px, w * 3);
   return t;
}

/* r29: the logo's oval badge - a 2:1 crop of the screenshot, faded to
   transparent at an elliptical edge and darkened towards the rim, made on
   the CPU (older SDL on the Pi has no reliable masking blend mode) */
#define BADGE_W 208           /* 2.6 : 1, drawn at the same shape */
#define BADGE_H 80
static SDL_Texture *badge_texture(const unsigned char *px, int w, int h)
{
   Uint32 *out = malloc((size_t)BADGE_W * BADGE_H * 4);
   SDL_Texture *t = NULL;
   int x, y, cw, ch, cx0, cy0;
   if (!out) return NULL;
   /* the crop: as wide as possible at the badge's shape, a little above the
      middle, where most games have their playfield action */
   cw = w; ch = cw * BADGE_H / BADGE_W;
   if (ch > h) { ch = h; cw = ch * BADGE_W / BADGE_H; }
   cx0 = (w - cw) / 2; cy0 = (h - ch) * 2 / 5;
   for (y = 0; y < BADGE_H; y++)
      for (x = 0; x < BADGE_W; x++) {
         double ex = (x + 0.5 - BADGE_W / 2.0) / (BADGE_W / 2.0), ey = (y + 0.5 - BADGE_H / 2.0) / (BADGE_H / 2.0);
         double r = sqrt(ex * ex + ey * ey), a, shade;
         int sx = cx0 + x * cw / BADGE_W, sy = cy0 + y * ch / BADGE_H;
         const unsigned char *p = px + ((size_t)sy * w + sx) * 3;
         a = r < 0.96 ? 1.0 : r < 1.0 ? (1.0 - r) / 0.04 : 0.0;          /* soft edge */
         shade = r < 0.55 ? 1.0 : 1.0 - (r - 0.55) * 0.9;                 /* darker towards the rim */
         out[y * BADGE_W + x] = ((Uint32)(a * 255) << 24) | ((Uint32)(p[0] * shade) << 16) |
                                ((Uint32)(p[1] * shade) << 8) | (Uint32)(p[2] * shade);
      }
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
   t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, BADGE_W, BADGE_H);
   if (t) { SDL_UpdateTexture(t, NULL, out, BADGE_W * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); }
   free(out);
   return t;
}

/* the gold rim (a thin elliptical ring) and the empty badge shown before
   any screenshots exist: made once, remade after a game (new renderer) */
static SDL_Texture *rim_tex, *blank_badge;
static void badge_extras(void)
{
   Uint32 *ring, *blank;
   int x, y;
   if (rim_tex && blank_badge) return;
   ring = malloc((size_t)BADGE_W * BADGE_H * 4 * 2);
   if (!ring) return;
   blank = ring + BADGE_W * BADGE_H;
   for (y = 0; y < BADGE_H; y++)
      for (x = 0; x < BADGE_W; x++) {
         double ex = (x + 0.5 - BADGE_W / 2.0) / (BADGE_W / 2.0), ey = (y + 0.5 - BADGE_H / 2.0) / (BADGE_H / 2.0);
         double r = sqrt(ex * ex + ey * ey), d = fabs(r - 0.975) / 0.022, a = d < 1.0 ? 1.0 - d : 0.0;
         double b = r < 0.96 ? 1.0 : r < 1.0 ? (1.0 - r) / 0.04 : 0.0;
         int g = (int)(40 + 30 * (1.0 - r));
         ring[y * BADGE_W + x] = ((Uint32)(a * 255) << 24) | 0xe9bd55;
         blank[y * BADGE_W + x] = ((Uint32)(b * 255) << 24) | ((Uint32)(g / 3) << 16) | ((Uint32)(g / 2) << 8) | (Uint32)(g + 20);
      }
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
   if (!rim_tex && (rim_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, BADGE_W, BADGE_H))) {
      SDL_UpdateTexture(rim_tex, NULL, ring, BADGE_W * 4); SDL_SetTextureBlendMode(rim_tex, SDL_BLENDMODE_BLEND);
   }
   if (!blank_badge && (blank_badge = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, BADGE_W, BADGE_H))) {
      SDL_UpdateTexture(blank_badge, NULL, blank, BADGE_W * 4); SDL_SetTextureBlendMode(blank_badge, SDL_BLENDMODE_BLEND);
   }
   free(ring);
}

static SNAP *snap_get(const char *name)
{
   int i, lru = 0, kind, w, h;
   char path[300];
   unsigned char *px;
   SNAP *s;
   if (!name || !*name) return NULL;
   snap_clock++;
   for (i = 0; i < NSNAP; i++) {
      if (snaps[i].state && !strcmp(snaps[i].name, name)) { snaps[i].used = snap_clock; return snaps[i].state == 1 ? &snaps[i] : NULL; }
      if (!snaps[i].state) { lru = i; break; }
      if (snaps[i].used < snaps[lru].used) lru = i;
   }
   s = &snaps[lru];
   if (s->sharp) SDL_DestroyTexture(s->sharp);
   if (s->blur) SDL_DestroyTexture(s->blur);
   if (s->badge) SDL_DestroyTexture(s->badge);
   memset(s, 0, sizeof *s);
   snprintf(s->name, sizeof s->name, "%s", name);
   s->used = snap_clock;
   s->state = 2;
   kind = snap_file(name, path, sizeof path);
   px = kind == 2 ? load_pcx(path, &w, &h) : kind == 1 ? load_ppm(path, &w, &h) : kind == 3 ? load_image(path, &w, &h) : NULL;
   if (!px) return NULL;
   s->sharp = rgb_texture(px, w, h, "0");
   {
      /* soft background: shrink about 6x with a box filter, then let the GPU
         stretch it back with linear filtering - a cheap, smooth blur */
      int bw = w / 6 > 4 ? w / 6 : 4, bh = h / 6 > 4 ? h / 6 : 4, x, y, k;
      unsigned char *sm = malloc((size_t)bw * bh * 3);
      if (sm) {
         for (y = 0; y < bh; y++)
            for (x = 0; x < bw; x++)
               for (k = 0; k < 3; k++) {
                  int sx0 = x * w / bw, sx1 = (x + 1) * w / bw, sy0 = y * h / bh, sy1 = (y + 1) * h / bh, sx, sy, sum = 0, cnt = 0;
                  for (sy = sy0; sy < sy1; sy++)
                     for (sx = sx0; sx < sx1; sx++) { sum += px[((size_t)sy * w + sx) * 3 + k]; cnt++; }
                  sm[((size_t)y * bw + x) * 3 + k] = (unsigned char)(cnt ? sum / cnt : 0);
               }
         s->blur = rgb_texture(sm, bw, bh, "1");
         free(sm);
      }
   }
   s->badge = badge_texture(px, w, h);
   free(px);
   s->w = w; s->h = h;
   if (!s->sharp) return NULL;
   if (s->blur) SDL_SetTextureBlendMode(s->blur, SDL_BLENDMODE_BLEND);
   s->state = 1;
   return s;
}

/* the screenshot for a game: its own, else its parent's */
static SNAP *game_snap(GAME *g)
{
   SNAP *s;
   if (!g || g->kind != 'S') return NULL;
   s = snap_get(g->name);
   if (!s && g->parent[0]) s = snap_get(g->parent);
   return s;
}

/* ---- status messages (downloads, problems), shown above the footer ---- */
static char dl_status[300];     /* last message for the user */
static Uint32 dl_status_at;
static int dl_status_err;       /* the message is a problem: show it longer, in red */

static int status_visible(void)
{
   return dl_status[0] && SDL_GetTicks() - dl_status_at < (dl_status_err ? 20000u : 6000u);
}

static void say(int err, const char *fmt, ...)
{
   va_list ap;
   va_start(ap, fmt);
   vsnprintf(dl_status, sizeof dl_status, fmt, ap);
   va_end(ap);
   dl_status_at = SDL_GetTicks();
   dl_status_err = err;
}

/* ---- making screenshots locally: the emulator runs the game headless for
        ~20 s of game time (-snapshot), scores the frames in memory and writes
        only the most colourful one.  Several games at once on multi-core Pis. ---- */
#define MAXJOBS 4
static pid_t gen_pids[MAXJOBS];
static char gen_names[MAXJOBS][32];
static int gen_jobs = 1;        /* parallel jobs for "all games" */
static char gen_failed[MAXG];   /* per games[] index */
static int gen_queue[MAXG], gen_qn, gen_total, gen_done;

static int gen_busy(void)
{
   int i, n = 0;
   for (i = 0; i < MAXJOBS; i++) if (gen_pids[i]) n++;
   return n;
}

static int gen_running(const char *name)
{
   int i;
   for (i = 0; i < MAXJOBS; i++) if (gen_pids[i] && !strcmp(gen_names[i], name)) return 1;
   return 0;
}

static void clean_dir(const char *dir)
{
   DIR *d = opendir(dir);
   struct dirent *e;
   char p[300];
   if (!d) return;
   while ((e = readdir(d)))
      if (e->d_name[0] != '.') { snprintf(p, sizeof p, "%s/%s", dir, e->d_name); unlink(p); }
   closedir(d);
}

/* r10a: working folders.  Normally snaps/tmp (making) and snaps/dl
   (downloading); if one of them can't be written (e.g. it was created by
   root when the menu once ran under sudo) a private folder in /tmp is used
   instead, so screenshots still work. */
static char gen_dir[300], dl_dir[300];
static char dl_info[320], dl_pic[320];   /* curl's output files */

static int dir_ok(const char *d)
{
   mkdir(d, 0755);
   return access(d, W_OK | X_OK) == 0;
}

static const char *work_dir(char *buf, size_t n, const char *sub)
{
   snprintf(buf, n, "snaps/%s", sub);
   if (dir_ok(buf)) return buf;
   snprintf(buf, n, "/tmp/vantage-%u-%s", (unsigned)getuid(), sub);
   mkdir(buf, 0700);
   return buf;
}

/* can new screenshots be saved at all? */
static int snaps_writable(void)
{
   return dir_ok("snaps");
}

static void snaps_problem(char *msg, size_t n)
{
   char cwd[256];
   if (!getcwd(cwd, sizeof cwd)) snprintf(cwd, sizeof cwd, ".");
   snprintf(msg, n, "Can't save screenshots in %s/snaps - run: sudo chown -R %s: %s", cwd,
            getenv("USER") ? getenv("USER") : "pi", cwd);
}

/* rename, or copy when the two are on different file systems */
static int move_file(const char *from, const char *to)
{
   FILE *a, *b;
   char buf[16384];
   size_t k;
   int ok = 1;
   if (rename(from, to) == 0) return 1;
   if (!(a = fopen(from, "rb"))) return 0;
   if (!(b = fopen(to, "wb"))) { fclose(a); return 0; }
   while ((k = fread(buf, 1, sizeof buf, a)) > 0)
      if (fwrite(buf, 1, k, b) != k) { ok = 0; break; }
   fclose(a);
   if (fclose(b) != 0) ok = 0;
   if (ok) unlink(from); else unlink(to);
   return ok;
}

static int gen_index(const char *name)
{
   int i;
   for (i = 0; i < ngames; i++) if (games[i].kind == 'S' && !strcmp(games[i].name, name)) return i;
   return -1;
}

static void gen_start(GAME *g)
{
   pid_t pid;
   int slot;
   char out[300];
   if (!g || gen_running(g->name)) return;
   for (slot = 0; slot < MAXJOBS && gen_pids[slot]; slot++) ;
   if (slot == MAXJOBS) return;
   if (!snaps_writable()) {
      char m[300];
      snaps_problem(m, sizeof m);
      say(1, "%s", m);
      {
         int idx = gen_index(g->name);
         if (idx >= 0) gen_failed[idx] = 1;    /* don't keep retrying */
      }
      return;
   }
   if (!gen_busy()) { work_dir(gen_dir, sizeof gen_dir, "tmp"); clean_dir(gen_dir); }
   snprintf(out, sizeof out, "%s/%s.ppm", gen_dir, g->name);
   unlink(out);
   pid = fork();
   if (pid == 0) {
      FILE *n = freopen("/dev/null", "w", stdout); (void)n;
      n = freopen("/dev/null", "w", stderr); (void)n;
      if (setpriority(PRIO_PROCESS, 0, 10) != 0) { }
      execl("./vantage", "./vantage", g->name, "-snapshot", out, (char *)NULL);
      _exit(127);
   }
   if (pid > 0) { gen_pids[slot] = pid; snprintf(gen_names[slot], sizeof gen_names[slot], "%s", g->name); }
}

/* returns 1 when a new screenshot became available */
static int gen_poll(void)
{
   int st, i, got = 0;
   for (i = 0; i < MAXJOBS; i++) {
      char tmp[300], p[300];
      int idx;
      if (!gen_pids[i] || waitpid(gen_pids[i], &st, WNOHANG) != gen_pids[i]) continue;
      gen_pids[i] = 0;
      snprintf(tmp, sizeof tmp, "%s/%s.ppm", gen_dir, gen_names[i]);
      snprintf(p, sizeof p, "snaps/%s.ppm", gen_names[i]);
      if (exists(tmp) && move_file(tmp, p)) { snap_forget(gen_names[i]); got = 1; }
      else if ((idx = gen_index(gen_names[i])) >= 0) gen_failed[idx] = 1;
      if (gen_total) gen_done++;
      got = 1;                  /* progress changed: redraw */
   }
   while (gen_qn && gen_busy() < gen_jobs) {
      GAME *g = &games[gen_queue[0]];
      memmove(gen_queue, gen_queue + 1, (size_t)(--gen_qn) * sizeof(int));
      gen_start(g);
   }
   if (!gen_busy() && !gen_qn) gen_total = gen_done = 0;
   return got;
}

static void gen_stop(void)
{
   int i, st, any = 0;
   for (i = 0; i < MAXJOBS; i++)
      if (gen_pids[i]) { kill(gen_pids[i], SIGTERM); waitpid(gen_pids[i], &st, 0); gen_pids[i] = 0; any = 1; }
   if (any && gen_dir[0]) clean_dir(gen_dir);
}

static int has_snap_file(GAME *g)
{
   char p[300];
   return snap_file(g->name, p, sizeof p) || (g->parent[0] && snap_file(g->parent, p, sizeof p));
}

static void gen_queue_all(void)
{
   int i;
   gen_qn = 0;
   for (i = 0; i < ngames && gen_qn < MAXG; i++)
      if (games[i].kind == 'S' && games[i].have && !has_snap_file(&games[i]) && !gen_failed[i] && !gen_running(games[i].name))
         gen_queue[gen_qn++] = i;
   gen_total = gen_qn + gen_busy();
   gen_done = 0;
}

/* ---- downloading screenshots (r13).  Sources, tried in order:
        1. libretro-thumbnails (github.com/libretro-thumbnails/MAME): MAME
           in-game snaps, then title screens, as plain PNG files.  The file
           names are MAME's full titles, so vantage-snaps.txt (made from
           MAME's game lists) gives each romset's file names.
        2. Arcade Database (adb.arcadeitalia.net, by motoschifo): the
           game's own MAME name, then its parent's.
        One request at a time, with curl.  Every request is logged in
        snaps/download.log so problems can be traced. ---- */
#define LT_BASE "https://raw.githubusercontent.com/libretro-thumbnails/MAME/master/"
#define ADB_QUERY "https://adb.arcadeitalia.net/service_scraper.php?ajax=query_mame&game_name="
#define ADB_CREDIT "Screenshots: libretro-thumbnails - Arcade Database by motoschifo (adb.arcadeitalia.net)"
#define NOTONLINE "snaps/notonline-r13.txt"   /* older lists are ignored: they could be wrong */
static pid_t dl_pid;
static int dl_stage;            /* 1 asking the Arcade Database, 2 fetching a picture */
static int dl_game = -1;        /* games[] index being fetched */
static int dl_try;              /* 0 libretro snap, 1 libretro title, 2 ADB own name, 3 ADB parent */
static char dl_failed[MAXG];    /* found nowhere (also kept in NOTONLINE) */
static int dl_queue[MAXG], dl_qn, dl_total, dl_done, dl_got;
static int dl_offline;          /* no connection / no curl: stop asking this session */
static char lt_snap[MAXG][160], lt_title[MAXG][160];   /* from vantage-snaps.txt */
static const char *dl_srcname = "";

static void lt_load(void)
{
   FILE *f = fopen("vantage-snaps.txt", "r");
   char line[512];
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      char *a, *b, *c;
      int i;
      if (line[0] == '#') continue;
      line[strcspn(line, "\r\n")] = 0;
      a = line;
      if (!(b = strchr(a, '|'))) continue;
      *b++ = 0;
      if ((c = strchr(b, '|'))) *c++ = 0;
      if ((i = gen_index(a)) < 0) continue;
      snprintf(lt_snap[i], sizeof lt_snap[i], "%s", b);
      if (c) snprintf(lt_title[i], sizeof lt_title[i], "%s", c);
   }
   fclose(f);
}

static void dl_notfound_load(void)
{
   FILE *f = fopen(NOTONLINE, "r");
   char line[64];
   lt_load();
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      int i;
      line[strcspn(line, "\r\n")] = 0;
      if ((i = gen_index(line)) >= 0) dl_failed[i] = 1;
   }
   fclose(f);
}

static void dl_notfound_save(void)
{
   FILE *f;
   int i;
   mkdir("snaps", 0755);
   f = fopen(NOTONLINE, "w");
   if (!f) return;
   for (i = 0; i < ngames; i++) if (dl_failed[i]) fprintf(f, "%s\n", games[i].name);
   fclose(f);
}

static int safe_name(const char *s)
{
   if (!*s) return 0;
   for (; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '_')) return 0;
   return 1;
}

/* percent-encode a path segment (spaces, brackets, apostrophes...) */
static void url_enc(char *out, size_t n, const char *in)
{
   size_t k = 0;
   for (; *in && k + 4 < n; in++) {
      unsigned char c = (unsigned char)*in;
      if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~')
         out[k++] = (char)c;
      else { snprintf(out + k, n - k, "%%%02X", c); k += 3; }
   }
   out[k] = 0;
}

/* log line: time, game, source, then curl's own report (http code, type,
   size, final address) and its exit code, added when it finishes */
static void dl_log(const char *fmt, ...)
{
   FILE *f = fopen("snaps/download.log", "a");
   va_list ap;
   if (!f) return;
   va_start(ap, fmt);
   vfprintf(f, fmt, ap);
   va_end(ap);
   fclose(f);
}

static pid_t dl_curl(const char *url, const char *out)
{
   pid_t pid;
   {  /* keep the log from growing without end */
      struct stat st;
      if (stat("snaps/download.log", &st) == 0 && st.st_size > 200000) rename("snaps/download.log", "snaps/download.old.log");
   }
   dl_log("%s %s ", games[dl_game].name, dl_srcname);
   pid = fork();
   if (pid == 0) {
      FILE *n = freopen("snaps/download.log", "a", stdout);
      if (!n) n = freopen("/dev/null", "w", stdout);
      n = freopen("/dev/null", "w", stderr); (void)n;
      usleep(250000);           /* a short pause between requests: be polite (GitHub answers 429 to bursts) */
      execlp("curl", "curl", "-sfL", "--proto", "=https", "--proto-redir", "=https", "-m", "30",
             "--max-filesize", "8000000", "-A", "Mozilla/5.0 (X11; Linux armv6l) vantage-pi/" VT_RELEASE,
             "-w", "http=%{http_code} type=%{content_type} bytes=%{size_download} url=%{url_effective}",
             "-o", out, url, (char *)NULL);
      _exit(127);
   }
   return pid > 0 ? pid : 0;
}

/* the value of a JSON string field, with \/ and friends undone */
static int json_str(const char *js, const char *key, char *out, size_t n)
{
   char pat[64];
   const char *p;
   size_t k = 0;
   snprintf(pat, sizeof pat, "\"%s\"", key);
   if (!(p = strstr(js, pat))) return 0;
   p += strlen(pat);
   while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ':') p++;
   if (*p != '"') return 0;
   for (p++; *p && *p != '"' && k + 1 < n; p++) {
      if (*p == '\\' && p[1]) { p++; if (*p == 'u') return 0; }
      out[k++] = *p;
   }
   out[k] = 0;
   return k > 0;
}

/* start the next applicable attempt for dl_game; dl_stage = 0 if none left */
static void dl_start_try(void)
{
   char url[700], enc[500];
   GAME *g = &games[dl_game];
   dl_stage = 0;
   if (!snaps_writable()) {
      snaps_problem(dl_status, sizeof dl_status); dl_status_at = SDL_GetTicks(); dl_status_err = 1;
      dl_offline = 1; dl_qn = 0;
      return;
   }
   work_dir(dl_dir, sizeof dl_dir, "dl");
   snprintf(dl_info, sizeof dl_info, "%s/info.json", dl_dir);
   snprintf(dl_pic, sizeof dl_pic, "%s/picture", dl_dir);
   for (; dl_try < 4; dl_try++) {
      if (dl_try == 0 || dl_try == 1) {
         const char *f = dl_try == 0 ? lt_snap[dl_game] : lt_title[dl_game];
         if (!f[0]) continue;
         url_enc(enc, sizeof enc, f);
         snprintf(url, sizeof url, LT_BASE "%s/%s", dl_try == 0 ? "Named_Snaps" : "Named_Titles", enc);
         dl_srcname = dl_try == 0 ? "libretro-snap" : "libretro-title";
         unlink(dl_pic);
         dl_pid = dl_curl(url, dl_pic);
         dl_stage = dl_pid ? 2 : 0;
         return;
      } else {
         const char *n = dl_try == 2 ? g->name : g->parent;
         if (!n[0] || !safe_name(n)) continue;
         snprintf(url, sizeof url, ADB_QUERY "%s", n);
         dl_srcname = "adb-query";
         unlink(dl_info);
         dl_pid = dl_curl(url, dl_info);
         dl_stage = dl_pid ? 1 : 0;
         return;
      }
   }
}

static int read_small(const char *path, char *buf, size_t n)
{
   FILE *f = fopen(path, "rb");
   size_t k;
   if (!f) return 0;
   k = fread(buf, 1, n - 1, f);
   fclose(f);
   buf[k] = 0;
   return (int)k;
}

static void dl_finish_game(int found)
{
   if (!found && dl_game >= 0) { dl_failed[dl_game] = 1; dl_notfound_save(); dl_log("%s not found anywhere\n", games[dl_game].name); }
   dl_game = -1;
   dl_stage = 0;
   if (dl_total) dl_done++;
}

/* picture formats a download may arrive in, by their first bytes */
static const char *img_ext(const unsigned char *m)
{
   if (m[0] == 0x89 && m[1] == 'P' && m[2] == 'N' && m[3] == 'G') return "png";
   if (m[0] == 0xff && m[1] == 0xd8) return "jpg";
   if (!memcmp(m, "GIF8", 4)) return "gif";
   if (!memcmp(m, "RIFF", 4) && !memcmp(m + 8, "WEBP", 4)) return "webp";
   if (m[0] == 'B' && m[1] == 'M') return "bmp";
   return NULL;
}

/* r12/r13: a game wants a download unless it has a better picture of its
   own: an F12 screenshot, or a downloaded/user picture.  A .ppm made from
   the ROMs doesn't count - the download replaces it. */
static int needs_snap(int i)
{
   char p[300];
   int k;
   if (games[i].kind != 'S') return 0;
   snprintf(p, sizeof p, "%s/%s.pcx", snap_dir, games[i].name); if (exists(p)) return 0;
   for (k = 0; pic_exts[k]; k++) { snprintf(p, sizeof p, "snaps/%s.%s", games[i].name, pic_exts[k]); if (exists(p)) return 0; }
   return 1;
}

/* returns 1 when a new screenshot became available */
static int dl_poll_inner(void);
static int dl_poll(void)
{
   /* 1 when anything shown changed: a new picture, progress or a message */
   int sig0 = dl_stage * 7 + dl_game * 131 + dl_done * 977 + dl_qn * 5003 + (int)dl_status_at, got = dl_poll_inner();
   return got || sig0 != dl_stage * 7 + dl_game * 131 + dl_done * 977 + dl_qn * 5003 + (int)dl_status_at;
}

static int dl_poll_inner(void)
{
   int st, got = 0;
   if (dl_pid) {
      int ec;
      if (waitpid(dl_pid, &st, WNOHANG) != dl_pid) return 0;
      dl_pid = 0;
      ec = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
      dl_log(" exit=%d\n", ec);
      if (ec == 127 || ec < 0) {
         say(1, "Downloads need curl (sudo apt install curl)");
         dl_offline = 1; dl_qn = 0; dl_game = -1; dl_stage = 0;
         return 0;
      }
      if (ec == 23) {                     /* couldn't write the file */
         say(1, "Can't save the download in %s (folder not writable, or the SD card is full)", dl_dir);
         dl_offline = 1; dl_qn = 0; dl_game = -1; dl_stage = 0;
         return 0;
      }
      if (ec == 6 || ec == 7 || ec == 28 || ec == 35 || ec == 60) {   /* no network, timeout, TLS */
         if (dl_try < 2) { dl_try = 2; dl_start_try(); if (dl_stage) return 0; }   /* GitHub unreachable: try the other site */
         say(1, "No connection for screenshot downloads (curl error %d) - see snaps/download.log", ec);
         dl_offline = 1; dl_qn = 0; dl_game = -1; dl_stage = 0;
         return 0;
      }
      if (dl_stage == 1) {
         static char js[65536];
         char img[300];
         if (ec == 0 && read_small(dl_info, js, sizeof js) &&
             (json_str(js, "url_image_ingame", img, sizeof img) || json_str(js, "url_image_title", img, sizeof img)) &&
             !strncmp(img, "https://", 8)) {
            unlink(dl_pic);
            dl_srcname = "adb-picture";
            dl_pid = dl_curl(img, dl_pic);
            dl_stage = dl_pid ? 2 : 0;
            if (!dl_stage) dl_finish_game(0);
         } else {
            dl_try++;
            dl_start_try();
            if (!dl_stage) dl_finish_game(0);
         }
      } else if (dl_stage == 2) {
         unsigned char m[12] = { 0 };
         FILE *f = fopen(dl_pic, "rb");
         int w = 0, h = 0, ok = 0;
         const char *ext = NULL;
         if (f) { ok = fread(m, 1, 12, f) == 12; fclose(f); }
         if (ok && ec == 0) ext = img_ext(m);
         ok = 0;
         if (ext) {
            unsigned char *px = load_image(dl_pic, &w, &h);
            char p[300];
            const char *name = games[dl_game].name;
            if (!px) dl_log("%s: a %s picture that can't be shown (JPEG/GIF/WebP need libsdl2-image)\n", name, ext);
            free(px);
            snprintf(p, sizeof p, "snaps/%s.%s", name, ext);
            if (px && move_file(dl_pic, p)) {
               int k;
               char old[300];
               for (k = 0; pic_exts[k]; k++)       /* drop the made one and any older download */
                  if (strcmp(pic_exts[k], ext)) { snprintf(old, sizeof old, "snaps/%s.%s", name, pic_exts[k]); unlink(old); }
               snprintf(old, sizeof old, "snaps/%s.ppm", name);
               unlink(old);
               snap_forget(name);
               if (games[dl_game].parent[0]) snap_forget(games[dl_game].parent);
               got = 1; dl_got++;
               dl_log("%s saved as %s (%dx%d)\n", name, p, w, h);
               dl_finish_game(1);
               ok = 1;
            }
         } else if (ec == 0)
            dl_log("%s: not a picture (starts %02x %02x %02x %02x)\n", games[dl_game].name, m[0], m[1], m[2], m[3]);
         if (!ok) {
            dl_try++;
            dl_start_try();
            if (!dl_stage) dl_finish_game(0);
         }
      }
   }
   while (!dl_pid && !dl_stage && dl_qn && !dl_offline && !needs_snap(dl_queue[0])) {
      memmove(dl_queue, dl_queue + 1, (size_t)(--dl_qn) * sizeof(int));   /* got one meanwhile */
      if (dl_total) dl_done++;
   }
   if (!dl_pid && !dl_stage && dl_qn && !dl_offline) {
      dl_game = dl_queue[0];
      memmove(dl_queue, dl_queue + 1, (size_t)(--dl_qn) * sizeof(int));
      dl_try = 0;
      dl_start_try();
      if (!dl_stage) dl_finish_game(0);
   }
   if (!dl_pid && !dl_stage && !dl_qn && dl_total) {
      if (!dl_offline) say(0, "Downloaded %d screenshot%s", dl_got, dl_got == 1 ? "" : "s");
      dl_total = dl_done = dl_got = 0;
   }
   return got;
}

static int dl_busy(void) { return dl_pid || dl_stage || dl_qn; }

/* while a game runs: stop the current request, carry on afterwards */
static void dl_pause(void)
{
   int g = dl_game;
   if (dl_pid) { int st; kill(dl_pid, SIGTERM); waitpid(dl_pid, &st, 0); dl_pid = 0; }
   dl_stage = 0; dl_game = -1;
   if (g >= 0 && dl_qn < MAXG) {
      memmove(dl_queue + 1, dl_queue, (size_t)dl_qn * sizeof(int));
      dl_queue[0] = g; dl_qn++;
      if (dl_total) dl_total++;   /* it will be counted again */
   }
}

static void dl_stop(void)
{
   if (dl_pid) { int st; kill(dl_pid, SIGTERM); waitpid(dl_pid, &st, 0); dl_pid = 0; }
   dl_stage = 0; dl_game = -1; dl_qn = 0; dl_total = dl_done = dl_got = 0;
   if (dl_dir[0]) clean_dir(dl_dir);
}

static void dl_add(int idx)
{
   int i;
   if (idx < 0 || idx == dl_game) return;
   for (i = 0; i < dl_qn; i++) if (dl_queue[i] == idx) return;
   if (dl_qn < MAXG) dl_queue[dl_qn++] = idx;
}

/* retry = 1 when the user asks: games not found before are tried again */
static void dl_queue_all(int retry)
{
   int i;
   dl_offline = 0;
   if (retry) { memset(dl_failed, 0, sizeof dl_failed); dl_notfound_save(); }
   for (i = 0; i < ngames; i++)
      if (needs_snap(i) && !dl_failed[i]) dl_add(i);
   dl_total = dl_qn + (dl_stage ? 1 : 0);
   dl_done = dl_got = 0;
   if (!dl_qn && !dl_stage) say(0, "Every game already has a downloaded picture (or an F12 screenshot)");
}

/* ------------------------------------------------------------------ */
/* display                                                             */
/* ------------------------------------------------------------------ */
static SDL_Texture *grad_tex, *vign_tex, *bar_tex;

static void build_bitmap_font(void)
{
   FILE *f = fopen("vantage.fnt", "rb");
   Uint32 *px = calloc(128 * 128, 4);
   int c, x, y;
   if (f) { if (fread(bmfont, 1, 2048, f) != 2048) memset(bmfont, 0, sizeof bmfont); fclose(f); }
   for (c = 0; c < 256; c++)
      for (y = 0; y < 8; y++)
         for (x = 0; x < 8; x++)
            if (bmfont[c * 8 + y] & (0x80 >> x))
               px[((c / 16) * 8 + y) * 128 + (c % 16) * 8 + x] = 0xffffffffu;
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
   bmtex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 128, 128);
   SDL_UpdateTexture(bmtex, NULL, px, 128 * 4);
   SDL_SetTextureBlendMode(bmtex, SDL_BLENDMODE_BLEND);
   free(px);
}

static void build_decor(void)
{
   Uint32 px[256];
   int i;
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
   /* background when there is no screenshot: deep blue to near black */
   for (i = 0; i < 256; i++) {
      int r = 10 + (255 - i) * 20 / 255, g = 12 + (255 - i) * 22 / 255, b = 30 + (255 - i) * 60 / 255;
      px[i] = 0xff000000u | r << 16 | g << 8 | b;
   }
   grad_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, 256);
   SDL_UpdateTexture(grad_tex, NULL, px, 4);
   /* vignette over the screenshot: darker at the top and bottom */
   for (i = 0; i < 256; i++) {
      int d = i < 128 ? 128 - i : i - 127;              /* 0 centre .. 128 edge */
      int a = 85 + d * 140 / 128;
      px[i] = (Uint32)a << 24;
   }
   vign_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, 256);
   SDL_UpdateTexture(vign_tex, NULL, px, 4);
   SDL_SetTextureBlendMode(vign_tex, SDL_BLENDMODE_BLEND);
   /* selection bar: bright on the left, fading out to the right */
   for (i = 0; i < 256; i++) px[i] = (Uint32)(230 - i * 200 / 255) << 24 | 0xffffff;
   bar_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 256, 1);
   SDL_UpdateTexture(bar_tex, NULL, px, 256 * 4);
   SDL_SetTextureBlendMode(bar_tex, SDL_BLENDMODE_BLEND);
}

static int video_open_once(char *err, size_t n)
{
#if defined(__arm__) || defined(__aarch64__)
   if (!getenv("SDL_RENDER_DRIVER")) SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2");
#endif
   SDL_SetHint("SDL_NO_SIGNAL_HANDLERS", "1");   /* r35: the menu handles SIGINT/SIGTERM itself, and logs them */
   if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) < 0) {
      snprintf(err, n, "SDL_Init: %s", SDL_GetError());
      return 0;
   }
   win = SDL_CreateWindow("pi-VAntAGE " VT_RELEASE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720,
                          getenv("VANTAGE_FE_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
   if (!win) { snprintf(err, n, "SDL_CreateWindow: %s", SDL_GetError()); SDL_Quit(); return 0; }
   ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
   if (!ren) {
      mlog("GPU renderer failed (%s), trying others", SDL_GetError());
      SDL_SetHint(SDL_HINT_RENDER_DRIVER, ""); ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
   }
   if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_TARGETTEXTURE);
   if (!ren) { snprintf(err, n, "SDL_CreateRenderer: %s", SDL_GetError()); SDL_DestroyWindow(win); win = NULL; SDL_Quit(); return 0; }
   return 1;
}

/* r35: open the screen, trying again for a few seconds: just after a game
   the display or GPU may not be free yet.  Every failure goes in the log. */
static int video_open(void)
{
   char err[300] = "";
   int tries;
   Uint32 t0 = 0;
   for (tries = 1; tries <= 8; tries++) {
      if (video_open_once(err, sizeof err)) break;
      mlog("screen: open failed (try %d of 8): %s", tries, err);
      if (tries == 1) t0 = SDL_GetTicks();
      if (tries == 8) {
         set_exit_why(1, "couldn't open the screen: %s", err);
         return 0;
      }
      usleep(tries < 4 ? 250000 : 750000);
   }
   if (tries > 1) mlog("screen: opened on try %d", tries);
   (void)t0;
   {
      static int logged;
      SDL_RendererInfo ri;
      int ow = 0, oh = 0;
      SDL_GetRendererOutputSize(ren, &ow, &oh);
      if (SDL_GetRendererInfo(ren, &ri) != 0) ri.name = "?";
      if (!logged) {
         SDL_version v;
         SDL_GetVersion(&v);
         mlog("screen: SDL %d.%d.%d, video %s, renderer %s, %dx%d", v.major, v.minor, v.patch,
              SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "?", ri.name, ow, oh);
         logged = 1;
      } else mlog("screen: reopened (%s, %dx%d), menu memory %ld kB", ri.name, ow, oh, mem_kb());
   }
   SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
   SDL_ShowCursor(SDL_DISABLE);
   if (tball_on()) SDL_SetRelativeMouseMode(SDL_TRUE);   /* 0.4: trackball motion, no pointer */
   build_bitmap_font();
   build_decor();
   W = H = 0;                     /* begin_frame sizes the canvas and fonts */
   {
      int i;
      njoys = 0;
      for (i = 0; i < SDL_NumJoysticks() && njoys < 4; i++)
         if ((joys[njoys] = SDL_JoystickOpen(i))) { joylive[njoys] = 0; joyopened[njoys] = SDL_GetTicks(); njoys++; }
      joyheld = 0;
   }
   return 1;
}

static void video_close(void)
{
   int i;
   for (i = 0; i < njoys; i++) SDL_JoystickClose(joys[i]);
   njoys = 0;
   txt_flush();
   snaps_flush();
   if (rim_tex) SDL_DestroyTexture(rim_tex);          /* r29 */
   if (blank_badge) SDL_DestroyTexture(blank_badge);
   rim_tex = blank_badge = NULL;
   for (i = 0; i < NFONTS; i++) { if (fonts[i] && pTTF_CloseFont) pTTF_CloseFont(fonts[i]); fonts[i] = NULL; }
   if (target) SDL_DestroyTexture(target);
   if (bmtex) SDL_DestroyTexture(bmtex);
   if (grad_tex) SDL_DestroyTexture(grad_tex);
   if (vign_tex) SDL_DestroyTexture(vign_tex);
   if (bar_tex) SDL_DestroyTexture(bar_tex);
   target = bmtex = grad_tex = vign_tex = bar_tex = NULL;
   if (ren) SDL_DestroyRenderer(ren);
   if (win) SDL_DestroyWindow(win);
   ren = NULL; win = NULL;
   ticks_base = SDL_GetTicks();        /* r31: the menu clock carries on from here */
   SDL_Quit();
}

static void fill(int x, int y, int w, int h, Uint32 rgb, int alpha)
{
   SDL_Rect r = { x, y, w, h };
   SDL_SetRenderDrawColor(ren, rgb >> 16, (rgb >> 8) & 255, rgb & 255, (Uint8)alpha);
   SDL_RenderFillRect(ren, &r);
}

static void frame_rect(int x, int y, int w, int h, Uint32 rgb, int alpha, int t)
{
   fill(x, y, w, t, rgb, alpha); fill(x, y + h - t, w, t, rgb, alpha);
   fill(x, y + t, t, h - 2 * t, rgb, alpha); fill(x + w - t, y + t, t, h - 2 * t, rgb, alpha);
}

/* a soft-cornered panel */
static void panel(int x, int y, int w, int h, Uint32 rgb, int alpha)
{
   int r = h / 6 < 6 ? h / 6 : 6;
   fill(x + r, y, w - 2 * r, h, rgb, alpha);
   fill(x, y + r, r, h - 2 * r, rgb, alpha);
   fill(x + w - r, y + r, r, h - 2 * r, rgb, alpha);
   if (r > 1) {
      fill(x + 1, y + 1, r - 1, r - 1, rgb, alpha / 2); fill(x + w - r, y + 1, r - 1, r - 1, rgb, alpha / 2);
      fill(x + 1, y + h - r, r - 1, r - 1, rgb, alpha / 2); fill(x + w - r, y + h - r, r - 1, r - 1, rgb, alpha / 2);
   }
}

static void begin_frame(void)
{
   int ow, oh, sideways = (set_rotdisplay == 90 || set_rotdisplay == 270), w, h;
   SDL_GetRendererOutputSize(ren, &ow, &oh);
   w = sideways ? oh : ow; h = sideways ? ow : oh;
   if (!target || W != w || H != h) {
      if (target) SDL_DestroyTexture(target);
      W = w; H = h;
      SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
      target = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, W, H);
      fonts_open();
   }
   SDL_SetRenderTarget(ren, target);
   SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
   SDL_RenderClear(ren);
}

static void end_frame(void)
{
   int ww, wh, sideways = (set_rotdisplay == 90 || set_rotdisplay == 270);
   SDL_Rect dst;
   {  /* test hook: VANTAGE_FE_SHOT=prefix dumps each frame as PPM */
      static int shot;
      const char *sp = getenv("VANTAGE_FE_SHOT");
      if (sp) {
         Uint32 *px = malloc((size_t)W * H * 4);
         char fn[300]; FILE *f; int i;
         if (px && SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, px, W * 4) == 0) {
            snprintf(fn, sizeof fn, "%s%03d.ppm", sp, shot++);
            if ((f = fopen(fn, "wb"))) {
               fprintf(f, "P6\n%d %d\n255\n", W, H);
               for (i = 0; i < W * H; i++) { unsigned char c[3] = { px[i] >> 16, px[i] >> 8, px[i] }; fwrite(c, 1, 3, f); }
               fclose(f);
            }
         }
         free(px);
      }
   }
   SDL_SetRenderTarget(ren, NULL);
   SDL_GetRendererOutputSize(ren, &ww, &wh);
   SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
   SDL_RenderClear(ren);
   (void)sideways;
   dst.w = W; dst.h = H;                /* rotated about its centre to fill the screen */
   dst.x = (ww - W) / 2; dst.y = (wh - H) / 2;
   SDL_RenderCopyEx(ren, target, NULL, &dst, set_rotdisplay, NULL, SDL_FLIP_NONE);
   SDL_RenderPresent(ren);
}

/* cover the canvas with a (blurred) texture keeping its aspect */
static void draw_cover(SDL_Texture *t, int tw, int th, int alpha)
{
   SDL_Rect d;
   double s = (double)W / tw;
   if (th * s < H) s = (double)H / th;
   d.w = (int)(tw * s) + 2; d.h = (int)(th * s) + 2;
   d.x = (W - d.w) / 2; d.y = (H - d.h) / 2;
   SDL_SetTextureAlphaMod(t, (Uint8)alpha);
   SDL_RenderCopy(ren, t, NULL, &d);
}
/* ------------------------------------------------------------------ */
/* launching                                                           */
/* ------------------------------------------------------------------ */
/* r22: hide the launch text.  Between the menu letting go of the screen and
   the game taking it (and back again) the Linux text console shows through,
   with boot messages, a blinking cursor and the emulator's own output.  With
   hidelaunch on, the console is cleared, its cursor hidden and typing not
   echoed, and the emulator's messages go to vantage-last.log instead, so the
   screen stays black.  Everything is put back when the menu exits. */
static int con_fd = -1, con_hidden, con_saved_ok;
static struct termios con_saved;

static void con_write(const char *str)
{
   size_t n = strlen(str);
   while (n) { ssize_t w = write(con_fd, str, n); if (w <= 0) break; str += w; n -= (size_t)w; }
}

static void con_hide(void)
{
   struct termios t;
   if (!set_hidelaunch || con_hidden) return;
   if (con_fd < 0) {
      if (isatty(0)) con_fd = 0;
      else if (isatty(1)) con_fd = 1;
      else con_fd = open("/dev/tty", O_RDWR | O_NOCTTY);
      if (con_fd < 0) return;                  /* no console: nothing shows anyway */
   }
   if (!con_saved_ok && tcgetattr(con_fd, &con_saved) == 0) con_saved_ok = 1;
   if (con_saved_ok) {
      t = con_saved;
      t.c_lflag &= ~(ECHO | ICANON);           /* keys pressed in a game don't print */
      tcsetattr(con_fd, TCSANOW, &t);
   }
   /* black on black, cursor off, screen and scrollback cleared */
   con_write("\033[0m\033[30;40m\033[?25l\033[2J\033[3J\033[H");
   con_hidden = 1;
}

static void con_show(void)
{
   if (!con_hidden) return;
   if (con_saved_ok) { tcflush(con_fd, TCIFLUSH); tcsetattr(con_fd, TCSANOW, &con_saved); }
   con_write("\033[0m\033[?25h\033[2J\033[H");
   con_hidden = 0;
}

static void con_crash(int sig)                 /* put the console back, then die as before */
{
   static const char hdr[] = "CRASH: the menu stopped with signal ";
   char num[16];
   int k = 0, v = sig;
   do num[k++] = (char)('0' + v % 10); while ((v /= 10) && k < 15);
   if (mlog_f) {                               /* r35: in the log, with a backtrace (async-signal-safe writes) */
      int fd = fileno(mlog_f);
      const char *nm = sig == SIGSEGV ? " (SIGSEGV, bad memory access)" : sig == SIGABRT ? " (SIGABRT, aborted)" :
                       sig == SIGBUS ? " (SIGBUS)" : sig == SIGFPE ? " (SIGFPE)" : sig == SIGILL ? " (SIGILL)" : "";
      if (write(fd, hdr, sizeof hdr - 1) < 0) {}
      while (k) if (write(fd, &num[--k], 1) < 0) {}
      if (write(fd, nm, strlen(nm)) < 0 || write(fd, "\n", 1) < 0) {}
#ifdef __GLIBC__
      {
         void *bt[48];
         int nb = backtrace(bt, 48);
         if (write(fd, "backtrace (release " VT_RELEASE "):\n", sizeof "backtrace (release " VT_RELEASE "):\n" - 1) < 0) {}
         backtrace_symbols_fd(bt, nb, fd);
      }
#endif
   }
   con_show();
   {
      static const char m[] = "vantage-menu: crashed - details in vantage-menu.log\n";
      if (write(2, m, sizeof m - 1) < 0) {}
   }
   signal(sig, SIG_DFL);
   raise(sig);
}

/* r35: at exit, after the console is back: log why, and say it on the terminal if it wasn't asked for */
static void exit_report(void)
{
   if (!exit_why[0]) { snprintf(exit_why, sizeof exit_why, "exit() called without a reason recorded"); exit_bad = 1; }
   mlog("menu stopped: %s", exit_why);
   if (exit_bad) {
      char cwd[300];
      if (!getcwd(cwd, sizeof cwd)) snprintf(cwd, sizeof cwd, ".");
      fprintf(stderr, "vantage-menu: stopped - %s\n(details in %s/vantage-menu.log)\n", exit_why, cwd);
   }
   if (mlog_f) { fclose(mlog_f); mlog_f = NULL; }
}

/* in the child: send the emulator's messages to vantage-last.log when they
   would otherwise land on the screen (not when they go to the journal) */
static void quiet_child(void)
{
   int fd;
   if (!set_hidelaunch || (!isatty(1) && !isatty(2))) return;
   fd = open("vantage-last.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
   if (fd < 0) fd = open("/dev/null", O_WRONLY);
   if (fd < 0) return;
   if (isatty(1)) dup2(fd, 1);
   if (isatty(2)) dup2(fd, 2);
   if (fd > 2) close(fd);
}

/* r14: scanline choices, as in MAME's: off, then 25% ... 100% strength */
static const char *scan_text(int v, char *buf, size_t n, const char *dflt)
{
   if (v < 0) snprintf(buf, n, "%s", dflt);
   else if (v == 0) snprintf(buf, n, "off");
   else if (v == 1) snprintf(buf, n, "on");
   else snprintf(buf, n, "%d%%", v);
   return buf;
}

/* r36: what a "default" scanlines choice comes to: the all-games setting, else vantage.cfg */
static const char *scan_vcfg(char *buf, size_t n)
{
   if (!vcfg_scanlines || vcfg_scanlevel <= 0) snprintf(buf, n, "off");
   else snprintf(buf, n, "%d%%", vcfg_scanlevel);
   return buf;
}

static int scan_next(int v)    /* default -> off -> 25 -> 50 -> 75 -> 100 -> default */
{
   if (v < 0) return 0;
   if (v == 0) return 25;
   if (v == 1 || v < 50) return 50;
   if (v < 75) return 75;
   if (v < 100) return 100;
   return -1;
}

/* r26: if the emulator ended with an error, say so on the menu, with the
   last line it printed when that went to vantage-last.log - otherwise a
   game that can't start just looks like nothing happened */
static int launch_status;
static void launch_report(void)
{
   char why[200] = "", line[300];
   int code;
   if (WIFSIGNALED(launch_status)) code = 128 + WTERMSIG(launch_status);
   else if (WIFEXITED(launch_status)) code = WEXITSTATUS(launch_status);
   else return;
   if (code == 0) return;
   {
      FILE *f = fopen("vantage-last.log", "r");
      if (f && set_hidelaunch && (isatty(1) || isatty(2))) {
         while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0]) snprintf(why, sizeof why, "%s", line);
         }
      }
      if (f) fclose(f);
   }
   if (code == 127)
      say(1, "The game couldn't start: the emulator didn't load%s%s", why[0] ? " - " : " (see vantage-last.log or journalctl -u vantage-menu)", why);
   else if (why[0])
      say(1, "The game ended with an error (code %d): %s", code, why);
   else
      say(1, "The game ended with an error (code %d) - details in vantage-last.log or journalctl -u vantage-menu", code);
}

static time_t game_t0;

static void launch(GAME *g)
{
   char *argv[40], fs[16], rd[16], sp[16], sl[16], ta[16];
   int scan = set_scanall;     /* per game overrides the all-games choice */
   int asnd = set_attractall;  /* r39 */
   int n = 0;
   GOPT *o = getopt_for(g->name, 0);
   pid_t pid;
   argv[n++] = "./vantage";
   argv[n++] = g->name;
   if (o) {
      if (o->orient == 1) argv[n++] = "-origrotate";
      if (o->orient == 2) argv[n++] = "-rol";
      if (o->orient == 3) argv[n++] = "-ror";
      if (o->scan >= 0) scan = o->scan;
      if (o->fskip >= 0) { snprintf(fs, sizeof fs, "%d", o->fskip); argv[n++] = "-frameskip"; argv[n++] = fs; }
      if (o->smooth == 1) argv[n++] = "-smooth";
      if (o->smooth == 0) argv[n++] = "-nosmooth";
      if (o->speed && o->speed != 100) { snprintf(sp, sizeof sp, "%d", o->speed); argv[n++] = "-speed"; argv[n++] = sp; }
      if (o->joy == 1) { argv[n++] = "-fourway"; argv[n++] = "-fourwayall"; }       /* r23 */
      if (o->joy == 0) { argv[n++] = "-nofourway"; argv[n++] = "-nofourwayall"; }
      if (o->assist >= 0) { snprintf(ta, sizeof ta, "%d", o->assist); argv[n++] = "-turnassist"; argv[n++] = ta; }
      if (o->asnd >= 0) asnd = o->asnd;
   }
   if (asnd == 0) argv[n++] = "-noattractsound";
   if (asnd == 1) argv[n++] = "-attractsound";
   if (scan == 0) argv[n++] = "-noscanlines";
   if (scan > 0) argv[n++] = "-scanlines";
   if (scan > 1) { snprintf(sl, sizeof sl, "%d", scan); argv[n++] = "-scanlevel"; argv[n++] = sl; }
   if (set_pixelperfect) argv[n++] = "-pixelperfect";
   snprintf(rd, sizeof rd, "%d", set_rotdisplay);
   argv[n++] = "-rotdisplay"; argv[n++] = rd;
   if (set_kiosk) argv[n++] = "-kiosk";   /* 0.2: no in-game Tab menu */
   argv[n] = NULL;

   snprintf(set_lastgame, sizeof set_lastgame, "%s", g->name);
   save_cfg();
   {  /* r35: the command line, in the log */
      char cmd[600] = "";
      int k;
      for (k = 0; k < n; k++) snprintf(cmd + strlen(cmd), sizeof cmd - strlen(cmd), "%s%s", k ? " " : "", argv[k]);
      mlog("launch %s (%s): %s", g->name, g->desc, cmd);
   }
   con_hide();                          /* r22: keep the console blank meanwhile */
   video_close();                       /* hand the screen to the emulator */
   game_t0 = time(NULL);
   pid = fork();
   if (pid == 0) {
      quiet_child();
      setenv("VANTAGE_SWAP12", o && o->swap12 ? "1" : "0", 1);
      execv("./vantage", argv);
      perror("vantage-menu: cannot start ./vantage");
      _exit(127);
   }
   if (pid > 0) {
      int st = 0;
      while (waitpid(pid, &st, 0) < 0) ;
      launch_status = st;
      if (WIFSIGNALED(st)) mlog("game %s ended after %ld s: killed by signal %d (%s)%s", g->name, (long)(time(NULL) - game_t0),
                                WTERMSIG(st), strsignal(WTERMSIG(st)), WCOREDUMP(st) ? ", core dumped" : "");
      else mlog("game %s ended after %ld s: exit code %d", g->name, (long)(time(NULL) - game_t0), WEXITSTATUS(st));
   } else mlog("launch %s: fork failed: %s", g->name, strerror(errno));
   if (quit_sig) mlog("signal %d (%s) arrived during the game", (int)quit_sig, strsignal(quit_sig));
   if (con_hidden && con_saved_ok) tcflush(con_fd, TCIFLUSH);   /* drop keys typed during the game */
   if (!video_open()) {
      char why[sizeof exit_why];
      snprintf(why, sizeof why, "%s", exit_why);
      exit_why[0] = 0;
      set_exit_why(1, "couldn't get the screen back after %s - %s", g->name, why);
      exit(1);
   }
   hk_down = 0;                         /* r26: SHIFT's release may have happened during the game */
   launch_report();                     /* r26: say so if the game failed */
}

/* ------------------------------------------------------------------ */
/* screens                                                             */
/* ------------------------------------------------------------------ */
enum { TAB_READY, TAB_ALL, TAB_ROADMAP, NTABS };
static const char *tabname[NTABS] = { "Ready to play", "All supported", "Roadmap" };
static int list[MAXG], nlist;

static void build_list(int tab)
{
   int i;
   nlist = 0;
   for (i = 0; i < ngames; i++) {
      GAME *g = &games[i];
      if (tab == TAB_ROADMAP ? g->kind != 'R' : g->kind != 'S') continue;
      /* r15: Ready to play = ROMs present and verified on the Pi port;
         untested games are only under All supported.
         r56: original games written for the port (Exile) count as ready */
      if (tab == TAB_READY && (!g->have || (g->note[0] != 'V' && g->note[0] != 'O'))) continue;
      list[nlist++] = i;
   }
   /* alphabetical for game lists, by board family for the roadmap */
   for (i = 1; i < nlist; i++) {
      int j = i, t = list[i];
      while (j > 0) {
         GAME *a = &games[list[j - 1]], *b = &games[t];
         int c = (tab == TAB_ROADMAP) ? 0 : strcasecmp(a->desc, b->desc);
         if (c <= 0) break;
         list[j] = list[j - 1]; j--;
      }
      list[j] = t;
   }
}

/* ---- animation state ---- */
static double scroll_pos;       /* list position, eases towards sel */
static SNAP *bg_cur, *bg_prev;
static char bg_cur_name[32], bg_prev_name[32];
static double bg_fade = 1.0;    /* 0..1 cross-fade from bg_prev to bg_cur */
static Uint32 last_tick;

static const char *orient_text(GAME *g)
{
   return g->origrot ? "vertical monitor, turned right" : "vertical monitor, turned left";
}

static void options_line(GAME *g, char *out, size_t n)
{
   static const char *orient[4] = { "", "original rotation", "rotate left", "rotate right" };
   GOPT *o = getopt_for(g->name, 0);
   out[0] = 0;
   if (!o) return;
   if (o->swap12) snprintf(out, n, "buttons 1 & 2 swapped");
   if (o->orient) snprintf(out + strlen(out), n - strlen(out), "%s%s", out[0] ? "  -  " : "", orient[o->orient & 3]);
   if (o->scan >= 0) { char t[16]; snprintf(out + strlen(out), n - strlen(out), "%sscanlines %s", out[0] ? "  -  " : "", scan_text(o->scan, t, sizeof t, "")); }
   if (o->fskip >= 0) snprintf(out + strlen(out), n - strlen(out), "%sframe skip %d", out[0] ? "  -  " : "", o->fskip);
   if (o->smooth >= 0) snprintf(out + strlen(out), n - strlen(out), "%ssmoothing %s", out[0] ? "  -  " : "", o->smooth ? "on" : "off");
   if (o->speed != 100) snprintf(out + strlen(out), n - strlen(out), "%sspeed %d%%", out[0] ? "  -  " : "", o->speed);
   if (o->joy >= 0) snprintf(out + strlen(out), n - strlen(out), "%s%s joystick", out[0] ? "  -  " : "", o->joy ? "4-way" : "8-way");
   if (o->assist == 0) snprintf(out + strlen(out), n - strlen(out), "%sturn assist off", out[0] ? "  -  " : "");
   else if (o->assist > 0) snprintf(out + strlen(out), n - strlen(out), "%sturn assist %d", out[0] ? "  -  " : "", o->assist);
   if (o->asnd >= 0) snprintf(out + strlen(out), n - strlen(out), "%sattract sound %s", out[0] ? "  -  " : "", o->asnd ? "on" : "off");
}

static const char *sep(void) { return use_ttf ? "  -  " : "  -  "; }

/* ---- top score, read from the emulator's hi/<game>.hi ---- */
/* returns 1 and the score when the game has saved scores and its format is
   known (hsfmt.h); re-read only when the file changes */
/* r36: one character of a game's initials, or 0 when it isn't a letter, digit or . - */
static char hs_char(int enc, unsigned char c)
{
   switch (enc) {
   case 0: case 1:                                       /* 0-9, then A = 0x0a */
      if (c <= 9) return (char)('0' + c);
      if (c >= 0x0a && c <= 0x23) return (char)('A' + c - 0x0a);
      if (enc == 1 && c == 0x2a) return '.';
      return 0;
   case 2: case 4:                                       /* Donkey Kong style: A = 0x11 (4: no digits) */
      if (enc == 2 && c <= 9) return (char)('0' + c);
      if (c >= 0x11 && c <= 0x2a) return (char)('A' + c - 0x11);
      return c == 0x2b ? '.' : c == 0x2c ? '-' : 0;
   case 3:                                               /* ASCII */
      if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '!') return (char)c;
      if (c >= 'a' && c <= 'z') return (char)(c - 32);
      return 0;
   default: return 0;
   }
}

static char top_initials[24];          /* r36: of the top entry, when the game keeps them */

static int top_score(const GAME *g, unsigned long *out)
{
   static char cname[64]; static time_t cmtime; static off_t csize; static int cok; static unsigned long cval;
   char path[128]; struct stat st; const HSFMT *f = NULL; int i;
   for (i = 0; i < (int)(sizeof hsfmt / sizeof hsfmt[0]); i++) if (!strcmp(hsfmt[i].name, g->name)) { f = &hsfmt[i]; break; }
   if (!f) return 0;
   snprintf(path, sizeof path, "hi/%s.hi", g->name);
   if (stat(path, &st) != 0) return 0;
   if (strcmp(cname, g->name) || st.st_mtime != cmtime || st.st_size != csize) {
      unsigned char data[2048], b[48]; int n = 0, len; FILE *fp = fopen(path, "rb");
      snprintf(cname, sizeof cname, "%s", g->name); cmtime = st.st_mtime; csize = st.st_size; cok = 0;
      if (!fp) return 0;
      len = (int)fread(data, 1, sizeof data, fp); fclose(fp);
      top_initials[0] = 0;
      for (i = 0; i < (int)(sizeof hsname / sizeof hsname[0]); i++)
         if (!strcmp(hsname[i].name, g->name)) {       /* r36: the initials, trimmed */
            const HSNAME *h = &hsname[i];
            int k, m = 0, any = 0;
            for (k = 0; k < h->len && m < (int)sizeof top_initials - 1; k++) {
               int o = h->off + k * h->step;
               char ch = o < len ? hs_char(h->enc, data[o]) : 0;
               if (!ch) ch = ' '; else if (ch != '.' && ch != '-') any = 1;
               if (ch == ' ' && (m == 0 || top_initials[m - 1] == ' ')) continue;
               top_initials[m++] = ch;
            }
            while (m && top_initials[m - 1] == ' ') m--;
            top_initials[any ? m : 0] = 0;
            break;
         }
      for (i = 0; i < f->nsrc; i++) {
         int o = f->src[i][0], l = f->src[i][1];
         if (o + l > len || n + l > (int)sizeof b) return 0;
         memcpy(b + n, data + o, l); n += l;
      }
      if (f->enc == 1 || f->enc == 3)                    /* least significant first */
         for (i = 0; i < n / 2; i++) { unsigned char t = b[i]; b[i] = b[n - 1 - i]; b[n - 1 - i] = t; }
      cval = 0; cok = 1;
      if (f->enc <= 1) {                                 /* packed BCD */
         for (i = 0; i < n; i++) {
            if ((b[i] >> 4) > 9 || (b[i] & 15) > 9) { cok = 0; break; }
            cval = cval * 100 + (b[i] >> 4) * 10 + (b[i] & 15);
         }
      } else if (f->enc <= 3) {                          /* a digit per byte, blanks before */
         int started = 0;
         for (i = 0; i < n; i++) {
            int d = b[i] - f->base;
            if (d >= 0 && d <= 9) { cval = cval * 10 + d; started = 1; }
            else if (started) { cok = 0; break; }
            else cval *= 10;
         }
      } else                                             /* binary, least significant first */
         for (i = n - 1; i >= 0; i--) cval = cval * 256 + b[i];
      cval *= f->mult;
   }
   if (cok) *out = cval;
   return cok;
}

/* the top score, small and quiet, centred just above the screenshot */
static int topscore_h(void) { return text_h(F_TINY) * 3 / 2; }
static void draw_topscore(const GAME *g, int cx, int ytop)
{
   unsigned long v; char num[32], buf[64]; int i, n, k = 0;
   if (!top_score(g, &v)) return;
   snprintf(num, sizeof num, "%lu", v);
   n = (int)strlen(num);
   for (i = 0; i < n; i++) {                            /* 1,234,567 */
      if (i && (n - i) % 3 == 0) buf[k++] = ',';
      buf[k++] = num[i];
   }
   buf[k] = 0;
   {
      char line[96];
      if (top_initials[0]) snprintf(line, sizeof line, "HIGH SCORE  %s   %s", buf, top_initials);   /* r36 */
      else snprintf(line, sizeof line, "HIGH SCORE  %s", buf);
      text_draw(F_TINY, line, cx, ytop + (topscore_h() - text_h(F_TINY)) / 2, 0xb894f4, 225, 1, 0);
   }
}

/* the preview: crisp screenshot in a frame, with a shadow, and the top score
   above it (a line is always kept for it, so the picture doesn't move) */
static void draw_preview(GAME *g, SNAP *s, int bx, int by, int bw, int bh)
{
   char buf[200];
   int sh = topscore_h();
   by += sh; bh -= sh;
   if (s) {
      /* show it with the arcade monitor's shape: 3:4 for vertical games */
      double ar = s->w < s->h ? 3.0 / 4.0 : 4.0 / 3.0;
      int dw = bw, dh = (int)(bw / ar);
      SDL_Rect d;
      if (dh > bh) { dh = bh; dw = (int)(bh * ar); }
      d.x = bx + (bw - dw) / 2; d.y = by + (bh - dh) / 2; d.w = dw; d.h = dh;
      fill(d.x + H / 90, d.y + H / 90, dw, dh, 0x000000, 140);
      SDL_SetTextureAlphaMod(s->sharp, 255);
      SDL_RenderCopy(ren, s->sharp, NULL, &d);
      frame_rect(d.x - 2, d.y - 2, dw + 4, dh + 4, 0xe8e8f0, 200, 2);
      draw_topscore(g, d.x + dw / 2, d.y - 2 - sh);
      return;
   }
   /* no screenshot */
   {
      int pw = bh * 3 / 4 < bw ? bh * 3 / 4 : bw, px = bx + (bw - pw) / 2;
      draw_topscore(g, px + pw / 2, by - sh);
      fill(px, by, pw, bh, 0x101828, 170);
      frame_rect(px, by, pw, bh, 0x6070a0, 160, 2);
      if (g->kind == 'R') {
         const char *fam = g->family;
         char fit[160];
         if (!strncmp(fam, "New board: ", 11)) fam += 11;
         text_fit(F_SMALL, fam, pw * 9 / 10, fit, sizeof fit);
         text_draw(F_SMALL, fit, px + pw / 2, by + bh / 2 - text_h(F_SMALL), 0x9fb4ff, 235, 1, 0);
         text_draw(F_TINY, "not emulated yet", px + pw / 2, by + bh / 2 + text_h(F_TINY) / 2, 0x8090b0, 220, 1, 0);
      } else if (!g->have) {
         text_draw(F_SMALL, "ROMs not found", px + pw / 2, by + bh / 2 - text_h(F_SMALL), 0xd08080, 230, 1, 0);
         snprintf(buf, sizeof buf, "%s/%s.zip", rom_dir, g->name);
         text_draw(F_TINY, buf, px + pw / 2, by + bh / 2 + 4, 0x8890a8, 220, 1, 0);
      } else if (dl_game >= 0 && !strcmp(games[dl_game].name, g->name)) {
         text_draw(F_SMALL, use_ttf ? "Downloading screenshot\xe2\x80\xa6" : "Downloading screenshot...", px + pw / 2, by + bh / 2 - text_h(F_SMALL) / 2, 0xc8d0ff, 230, 1, 0);
      } else if (gen_running(g->name)) {
         text_draw(F_SMALL, "Making a screenshot\xe2\x80\xa6", px + pw / 2, by + bh / 2 - text_h(F_SMALL) / 2, 0xc8d0ff, 230, 1, 0);
      } else
         text_draw(F_SMALL, "No screenshot yet", px + pw / 2, by + bh / 2 - text_h(F_SMALL) / 2, 0x8890a8, 220, 1, 0);
   }
}

/* status badge: coloured pill + caption */
static int badge(int x, int y, const char *label, Uint32 col, const char *caption, int maxw)
{
   int pad = fontpx[F_TINY] / 2 + 2, tw = text_w(F_TINY, label), bh = text_h(F_TINY) + pad / 2;
   char fit[200];
   panel(x, y, tw + pad * 2, bh, col, 230);
   text_draw(F_TINY, label, x + pad, y + pad / 4, 0x0a0a10, 255, 0, 0);
   if (caption && *caption) {
      text_fit(F_SMALL, caption, maxw - tw - pad * 3, fit, sizeof fit);
      text_draw(F_SMALL, fit, x + tw + pad * 3, y + (bh - text_h(F_SMALL)) / 2, 0xd8dce8, 235, 0, 1);
   }
   return bh;
}

/* r32: lines kept for the trivia blurb - the 8x8 fallback font is wider but shorter, so one more */
static int blurb_lines(void) { return use_ttf ? 3 : 4; }

static void draw_info(GAME *g, int x, int y, int w)
{
   char buf[300], fit[300];
   int lh;
   {  /* r32: a trivia blurb in place of the title (the list already shows it),
         picked at random each time the game is selected */
      static char last[32];
      static int pick;
      const char *t = NULL;
      int i;
      for (i = 0; i < (int)(sizeof trivia / sizeof trivia[0]); i++)
         if (!strcmp(trivia[i].name, g->name)) {
            if (strcmp(last, g->name)) { snprintf(last, sizeof last, "%s", g->name); pick = rand() % trivia[i].n; }
            t = trivia[i].txt[pick % trivia[i].n];
            break;
         }
      if (!t) {
         if (g->kind == 'S') snprintf(buf, sizeof buf, "%s", g->desc);
         else snprintf(buf, sizeof buf, "%s needs hardware VAntAGE doesn't emulate yet.", g->desc);
         t = buf;
      }
      {  /* up to three lines, sitting on the bottom of their space so the lines below stay put */
         int nl = blurb_lines(), th = text_wrap(F_SMALL, t, x, y, w, nl, 0, -1);
         text_wrap(F_SMALL, t, x, y + text_h(F_SMALL) * nl - th, w, nl, 0xf2e2b8, 240);
         y += text_h(F_SMALL) * nl + fontpx[F_TINY] / 2;
      }
   }
   if (g->kind == 'S') {
      if (g->parent[0]) snprintf(buf, sizeof buf, "%s%sclone of %s%s%d Z80 CPU%s", g->name, sep(), g->parent, sep(), g->cpus, g->cpus > 1 ? "s" : "");
      else snprintf(buf, sizeof buf, "ROM set %s%s%d Z80 CPU%s", g->name, sep(), g->cpus, g->cpus > 1 ? "s" : "");
      text_fit(F_SMALL, buf, w, fit, sizeof fit);
      text_draw(F_SMALL, fit, x, y, 0xb8c4e0, 235, 0, 1);
      y += text_h(F_SMALL);
      {  /* r31: players, joystick and buttons, in place of the monitor rotation */
         const CTLINFO *c = NULL;
         int i;
         for (i = 0; i < (int)(sizeof ctlinfo / sizeof ctlinfo[0]); i++) if (!strcmp(ctlinfo[i].name, g->name)) { c = &ctlinfo[i]; break; }
         if (c) {
            static const char *joyname[10] = { "", "", "left/right joystick", "up/down joystick", "4-way joystick", "", "", "", "8-way joystick", "two 8-way joysticks" };
            char pl[48];
            if (c->players <= 1) snprintf(pl, sizeof pl, "1 player");
            else snprintf(pl, sizeof pl, "1-%d players%s", c->players, c->alt == 1 ? ", alternating" : c->alt == 0 ? " at once" : "");
            snprintf(buf, sizeof buf, "%s%s%s", pl, sep(), joyname[c->joy % 10]);
            text_fit(F_SMALL, buf, w, fit, sizeof fit);
            text_draw(F_SMALL, fit, x, y, 0xb8c4e0, 235, 0, 1);
            y += text_h(F_SMALL);
            if (!c->nbtn) snprintf(buf, sizeof buf, "No buttons - joystick only");
            else if (!c->known || !c->btn[0][0]) snprintf(buf, sizeof buf, "%d button%s", c->nbtn, c->nbtn > 1 ? "s" : "");
            else {
               buf[0] = 0;
               for (i = 0; i < c->nbtn && i < 3; i++)
                  snprintf(buf + strlen(buf), sizeof buf - strlen(buf), "%sButton %d: %s", i ? (use_ttf ? "   \xc2\xb7   " : "   ") : "", i + 1, c->btn[(i < 2 && c->nbtn >= 2 && getopt_for(g->name, 0) && getopt_for(g->name, 0)->swap12) ? 1-i : i][0] ? c->btn[(i < 2 && c->nbtn >= 2 && getopt_for(g->name, 0) && getopt_for(g->name, 0)->swap12) ? 1-i : i] : "-");
            }
            text_fit(F_SMALL, buf, w, fit, sizeof fit);
            text_draw(F_SMALL, fit, x, y, 0xf0d890, 235, 0, 1);
            y += text_h(F_SMALL);
         } else {
            snprintf(buf, sizeof buf, "%s", orient_text(g));
            text_fit(F_SMALL, buf, w, fit, sizeof fit);
            text_draw(F_SMALL, fit, x, y, 0xb8c4e0, 235, 0, 1);
            y += text_h(F_SMALL);
         }
      }
      y += fontpx[F_TINY] / 2;
      if (!g->have) lh = badge(x, y, "ROMS MISSING", 0xe07070, "add the zip to the roms folder", w);
      else if (g->note[0] == 'V') lh = badge(x, y, "VERIFIED", 0x6fdc8c, "identical to DOS VAntAGE 1.13p1", w);
      else if (g->note[0] == 'O') lh = badge(x, y, "ORIGINAL", 0xffd040, "written for pi-VAntAGE, tested", w);
      else lh = badge(x, y, "UNTESTED", 0xf0c060, "not yet checked on the Pi port", w);
      y += lh + fontpx[F_TINY] / 2;
      options_line(g, buf, sizeof buf);
      if (buf[0]) {
         text_fit(F_SMALL, buf, w, fit, sizeof fit);
         text_draw(F_SMALL, fit, x, y, 0x8fd8ff, 235, 0, 1);
      }
   } else {
      lh = badge(x, y, "ROADMAP", 0x8fa8ff, g->family, w);
      y += lh + fontpx[F_TINY] / 2;
      text_wrap(F_SMALL, g->note[0] ? g->note : "Planned - not emulated yet", x, y, w, 2, 0xd8dce8, 230);
   }
}

static void draw_background(GAME *g)
{
   SNAP *s = game_snap(g);
   const char *nm = s ? s->name : "";
   if (strcmp(nm, bg_cur_name)) {          /* selection changed: start a cross-fade */
      bg_prev = bg_cur; snprintf(bg_prev_name, sizeof bg_prev_name, "%s", bg_cur_name);
      bg_cur = s; snprintf(bg_cur_name, sizeof bg_cur_name, "%s", nm);
      bg_fade = fast_anim ? 1.0 : 0.0;
   }
   /* the cached SNAP pointers may have been reused for other games */
   if (bg_prev && strcmp(bg_prev->name, bg_prev_name)) bg_prev = NULL;
   if (bg_cur && strcmp(bg_cur->name, bg_cur_name)) bg_cur = s;
   SDL_RenderCopy(ren, grad_tex, NULL, NULL);
   if (bg_prev && bg_prev->blur && bg_fade < 1.0) draw_cover(bg_prev->blur, bg_prev->w, bg_prev->h, (int)(255 * (1.0 - bg_fade)));
   if (bg_cur && bg_cur->blur) draw_cover(bg_cur->blur, bg_cur->w, bg_cur->h, (int)(255 * bg_fade));
   fill(0, 0, W, H, 0x05060c, 95);                        /* subtle: dim it */
   SDL_RenderCopy(ren, vign_tex, NULL, NULL);
}

static int portrait(void) { return W < H; }

/* height taken by the header */
/* r30: the logo badge's height, 40% larger than r29's */
static int logo_zh(void) { return portrait() ? text_h(F_BIG) * 7 / 5 : fontpx[F_HUGE] * 168 / 100; }

static int header_h(void)
{
   if (portrait()) return H / 40 + logo_zh() + text_h(F_TINY) + text_h(F_SMALL) * 2 + text_h(F_TINY);
   return H / 40 + fontpx[F_HUGE] * 3 / 2 + text_h(F_TINY);
}

/* r29: the logo badge cycles through the games' screenshots: a new one
   every 7 s, cross-faded over a second */
static int bd_game[2] = { -1, -1 };   /* [0] showing, [1] fading out */
static double bd_fade = 1.0;
static Uint32 bd_next;
static int bd_order[MAXG], bd_n, bd_pos;
static char bd_src[32];               /* r31: whose picture is showing (a clone may use its parent's) */

static int badge_tick(double dt)
{
   Uint32 now = SDL_GetTicks();
   int busy = 0;
   if (!bd_n) {                       /* a shuffled order of all games, once */
      int i;
      for (i = 0; i < ngames; i++) bd_order[bd_n++] = i;
      for (i = bd_n - 1; i > 0; i--) { int j = rand() % (i + 1), t = bd_order[i]; bd_order[i] = bd_order[j]; bd_order[j] = t; }
   }
   if (now >= bd_next) {
      int tries;
      bd_next = now + 4700;          /* r30: 50% faster than r29's 7 s */
      for (tries = 0; tries < bd_n; tries++) {
         int g = bd_order[bd_pos];
         bd_pos = (bd_pos + 1) % bd_n;
         char p[300];
         const char *src = games[g].kind != 'S' ? NULL : snap_file(games[g].name, p, sizeof p) ? games[g].name :
                           games[g].parent[0] && snap_file(games[g].parent, p, sizeof p) ? games[g].parent : NULL;
         if (src && strcmp(src, bd_src)) {             /* a different picture from the one showing */
            snprintf(bd_src, sizeof bd_src, "%s", src);
            bd_game[1] = bd_game[0]; bd_game[0] = g;
            bd_fade = fast_anim || bd_game[1] < 0 ? 1.0 : 0.0;
            busy = 1;
            break;
         }
      }
   }
   if (bd_fade < 1.0) { bd_fade += dt * 1.5; if (bd_fade > 1.0) bd_fade = 1.0; busy = 1; }
   return busy;
}

static void draw_badge_tex(SDL_Texture *t, int x, int y, int w, int h, int alpha)
{
   SDL_Rect d = { x, y, w, h };
   if (!t || alpha <= 0) return;
   SDL_SetTextureAlphaMod(t, (Uint8)(alpha > 255 ? 255 : alpha));
   SDL_RenderCopy(ren, t, NULL, &d);
}

/* the logo: an oval of screenshots with a thin gold rim, the name over it,
   and three tapered speed stripes trailing off to the right */
static int logo_width(int bh) { return bh * BADGE_W / BADGE_H + bh * 125 / 100; }
static void draw_logo(int x, int y, int zh)
{
   int bh = zh, bw = bh * BADGE_W / BADGE_H, f = F_BIG, tw, i, k;
   int cy = y + zh / 2;
   while (f < F_TINY && text_w(f, "pi-VAntAGE") > bw * 88 / 100) f++;   /* the largest that fits */
   tw = text_w(f, "pi-VAntAGE");
   SNAP *a = bd_game[0] >= 0 ? game_snap(&games[bd_game[0]]) : NULL;
   SNAP *b = bd_game[1] >= 0 && bd_fade < 1.0 ? game_snap(&games[bd_game[1]]) : NULL;
   badge_extras();
   if (!a || !a->badge) draw_badge_tex(blank_badge, x, y, bw, bh, 230);
   else {
      if (b && b->badge) { SDL_SetTextureColorMod(b->badge, 175, 175, 190); draw_badge_tex(b->badge, x, y, bw, bh, (int)(205 * (1.0 - bd_fade))); }
      SDL_SetTextureColorMod(a->badge, 175, 175, 190);
      draw_badge_tex(a->badge, x, y, bw, bh, (int)(205 * (b ? bd_fade : 1.0)));
   }
   draw_badge_tex(rim_tex, x, y, bw, bh, 210);
   {  /* speed stripes: gold, amber, red; shorter and lower each, fading out */
      static const Uint32 col[3] = { 0xe9bd55, 0xe08a3c, 0xc8503a };
      int sh = bh / 14 > 2 ? bh / 14 : 2, gap = sh * 2;
      for (k = 0; k < 3; k++) {
         int len = bh * (125 - k * 30) / 100, sy = cy - gap + k * gap - sh / 2, segs = 24;
         int sx = x + bw - bh / 20 + k * bh / 12;
         for (i = 0; i < segs; i++) fill(sx + len * i / segs, sy, len / segs + 1, sh, col[k], 200 - i * 8);
      }
   }
   text_draw(f, "pi-VAntAGE", x + (bw - tw) / 2, cy - text_h(f) / 2, 0xe9bd55, 255, 0, 1);
}

static void draw_header(int tab)
{
   int x = W / 25, y = H / 40, i, tx, ty;
   int zh = logo_zh();
   char buf[160];
   /* "pi-VAntAGE": the Pi port, not Brian Lewis's original DOS VAntAGE.
      r29: smaller, on a badge.  In landscape it shares the row with the
      tabs: step down a size if it would reach them (the wide 8x8 fallback
      font needs this) */
   if (!portrait()) {
      int tf = F_SMALL, pad = fontpx[tf] * 3 / 4, total = 0;
      for (i = 0; i < NTABS; i++) total += text_w(tf, tabname[i]) + pad * 3;
      while (zh > 16 && x + logo_width(zh) > W - W / 25 - total + pad - fontpx[F_SMALL]) zh = zh * 9 / 10;
   }
   {
      int ly = portrait() ? y : y + (fontpx[F_HUGE] * 3 / 2 - zh) / 2;
      if (ly < H / 80) ly = H / 80;
      draw_logo(x, ly, zh);
   }
   /* tabs as pills: right aligned beside the logo, or on their own row in portrait */
   {
      int tf = portrait() ? F_TINY : F_SMALL, pad = fontpx[tf] * 3 / 4, total = 0;
      for (i = 0; i < NTABS; i++) total += text_w(tf, tabname[i]) + pad * 3;
      tx = portrait() ? (W + total) / 2 : W - W / 25;          /* centred row in portrait */
      ty = portrait() ? y + logo_zh() + text_h(F_TINY) / 2 : y + fontpx[F_HUGE] / 4;
      for (i = NTABS - 1; i >= 0; i--) {
         int tw = text_w(tf, tabname[i]), ph = text_h(tf) + pad / 2;
         int px = tx - tw - pad * 2;
         if (i == tab) panel(px, ty, tw + pad * 2, ph, 0x3a5bd8, 220);
         else panel(px, ty, tw + pad * 2, ph, 0x101830, 140);
         text_draw(tf, tabname[i], px + pad, ty + pad / 4, i == tab ? 0xffffff : 0x98a4c8, 255, 0, i == tab);
         tx = px - pad;
      }
      /* build information: small and quiet, under the tabs (right aligned, or centred in portrait) */
      {
         const char *bi = use_ttf ? "Build " VT_RELEASE "  \xc2\xb7  Raspberry Pi" : "Build " VT_RELEASE " - Raspberry Pi";
         int ph = text_h(tf) + pad / 2, by = ty + ph + text_h(F_TINY) / 3;
         if (portrait()) text_draw(F_TINY, bi, W / 2, by, 0x7f8aac, 200, 1, 0);
         else text_draw(F_TINY, bi, W - W / 25, by, 0x7f8aac, 200, 2, 0);
      }
   }
   buf[0] = 0;
   if (dl_total && dl_busy())
      snprintf(buf, sizeof buf, "Downloading screenshots %d of %d\xe2\x80\xa6", dl_done + 1 > dl_total ? dl_total : dl_done + 1, dl_total);
   else if (gen_busy() || gen_qn) {
      if (gen_total) snprintf(buf, sizeof buf, "Making screenshots %d of %d\xe2\x80\xa6", gen_done + 1 > gen_total ? gen_total : gen_done + 1, gen_total);
      else snprintf(buf, sizeof buf, "Making a screenshot\xe2\x80\xa6");
   }
   if (buf[0]) {
      char fit[160];
      if (!use_ttf) { char *p = strstr(buf, "\xe2\x80\xa6"); if (p) strcpy(p, "..."); }
      text_fit(F_TINY, buf, portrait() ? W * 9 / 10 : W * 5 / 10, fit, sizeof fit);
      if (portrait()) text_draw(F_TINY, fit, W / 2, header_h() - text_h(F_TINY) * 3 / 2, 0xa8b4d8, 220, 1, 1);
      else text_draw(F_TINY, fit, W - W / 25, header_h() - text_h(F_TINY) * 3 / 2, 0xa8b4d8, 220, 2, 1);   /* r30: right, under the build line */
   }
}

static void draw_footer(GAME *g)
{
   int bh = text_h(F_TINY) * 2;
   const char *legend;
   if (status_visible()) {          /* messages get a full-width line of their own */
      char fit[320];
      int mh = text_h(F_TINY) * 2;
      fill(0, H - bh - mh, W, mh, dl_status_err ? 0x401010 : 0x101830, 210);
      text_fit(F_TINY, dl_status, W - W / 20, fit, sizeof fit);
      text_draw(F_TINY, fit, W / 2, H - bh - mh + (mh - text_h(F_TINY)) / 2, dl_status_err ? 0xffd0c0 : 0xc8d0ff, 255, 1, 0);
   }
   fill(0, H - bh, W, bh, 0x000000, 130);
   if (!g) legend = "Start: next tab     Esc: menu";
   else if (g->kind == 'R') legend = "Up/Down: browse     Start: next tab     Esc: menu";
   else if (!g->have) legend = set_kiosk ? "Up/Down: browse     Start: next tab" : "Up/Down: browse     B2: options     Start: next tab     Esc: menu";
   else legend = set_kiosk ? "B1: play     Up/Down: browse     Left/Right: page     Start: next tab"
                           : "B1: play     B2: options     Up/Down: browse     Left/Right: page     Start: next tab     Esc: menu";
   {
      char fit[200];
      text_fit(F_TINY, legend, W - W / 20, fit, sizeof fit);
      text_draw(F_TINY, fit, W / 2, H - bh + (bh - text_h(F_TINY)) / 2, 0xb0b8d0, 230, 1, 0);
   }
}

static void draw_list(int tab, int sel, int lx, int ly0, int lw, int lh)
{
   int pitch = text_h(F_MED) * 3 / 2, cy = ly0 + lh / 2, i;
   int first = (int)scroll_pos - lh / pitch / 2 - 2, last = (int)scroll_pos + lh / pitch / 2 + 2;
   char fit[200], buf[64];
   if (!nlist) {
      text_draw(F_MED, tab == TAB_READY ? "No ROM sets found" : "Nothing here", lx, cy - text_h(F_MED), 0xe0e4f0, 240, 0, 1);
      if (tab == TAB_READY) text_draw(F_SMALL, "Copy <game>.zip files to the roms folder", lx, cy + text_h(F_SMALL) / 2, 0xa0a8c0, 230, 0, 1);
      return;
   }
   /* selection bar */
   {
      int bh = text_h(F_BIG) * 13 / 10;
      SDL_Rect r = { lx - W / 80, cy - bh / 2, lw + W / 80, bh };
      SDL_SetTextureColorMod(bar_tex, 0x3a, 0x5b, 0xd8);
      SDL_SetTextureAlphaMod(bar_tex, 200);
      SDL_RenderCopy(ren, bar_tex, NULL, &r);
      fill(r.x, r.y, W / 220 + 2, r.h, 0xf6c445, 255);     /* gold accent */
   }
   if (first < 0) first = 0;
   if (last > nlist - 1) last = nlist - 1;
   for (i = first; i <= last; i++) {
      GAME *g = &games[list[i]];
      double d = i - scroll_pos;
      int y, alpha, f;
      double ad = d < 0 ? -d : d;
      Uint32 col;
      if (ad < 0.5) {                       /* the selected game */
         f = F_BIG;
         y = cy + (int)(d * pitch) - text_h(F_BIG) / 2;
         alpha = 255;
         col = (g->kind == 'S' && !g->have) ? 0xc0c4cc : 0xffffff;
      } else {
         f = F_MED;
         y = cy + (int)(d * pitch) + (d > 0 ? text_h(F_BIG) / 3 : -text_h(F_BIG) / 3) - text_h(F_MED) / 2;
         alpha = (int)(235 - ad * 30);
         if (alpha < 45) alpha = 45;
         col = g->kind == 'R' ? 0xa8b8ff : g->have ? 0xe4e8f4 : 0x8c92a4;
      }
      if (y + text_h(f) < ly0 || y > ly0 + lh) continue;
      text_fit(f, g->desc, lw - W / 60, fit, sizeof fit);
      text_draw(f, fit, lx + W / 60, y, col, alpha, 0, 1);
   }
   snprintf(buf, sizeof buf, "%d / %d", sel + 1, nlist);
   text_draw(F_TINY, buf, lx + lw, ly0 + lh - text_h(F_TINY), 0x8890a8, 200, 2, 0);
}

static void draw_main(int tab, int sel)
{
   GAME *g = nlist ? &games[list[sel]] : NULL;
   int top = header_h(), bottom = H - text_h(F_TINY) * 2 - H / 40;
   if (g) draw_background(g);
   else SDL_RenderCopy(ren, grad_tex, NULL, NULL);
   draw_header(tab);
   if (W >= H) {                                    /* landscape: list left, details right */
      int lx = W / 25, lw = W * 46 / 100;
      int rx = W * 55 / 100, rw = W - rx - W / 25;
      int ph = (bottom - top) * 55 / 100;     /* r32: 58% before; room for the blurb's third line */
      draw_list(tab, sel, lx, top, lw, bottom - top);
      {  /* test hook: VANTAGE_FE_TRIVIACHECK lists the blurbs that would be cut short at this size */
         static int done;
         if (!done && getenv("VANTAGE_FE_TRIVIACHECK")) {
            int i, k, nl = blurb_lines();
            done = 1;
            for (i = 0; i < (int)(sizeof trivia / sizeof trivia[0]); i++)
               for (k = 0; k < trivia[i].n; k++)
                  if (text_wrap(F_SMALL, trivia[i].txt[k], 0, 0, rw, nl + 5, 0, -1) > text_h(F_SMALL) * nl)
                     printf("trivia too long (%dx%d, %s): %s\n", W, H, use_ttf ? "ttf" : "8x8", trivia[i].txt[k]);
            printf("trivia check done\n");
         }
      }
      if (g) {
         draw_preview(g, game_snap(g), rx, top, rw, ph);
         draw_info(g, rx, top + ph + fontpx[F_MED], rw);
      }
   } else {                                         /* portrait (rotated monitor) */
      int ph = (bottom - top) * 30 / 100, ix = W / 14, iw = W - 2 * ix;
      int infoh = text_h(F_SMALL) * (4 + blurb_lines()) + text_h(F_TINY) * 3;   /* r32: blurb lines in place of the title */
      int ly = top + ph + fontpx[F_SMALL] + infoh;
      if (g) {
         draw_preview(g, game_snap(g), ix, top, iw, ph);
         draw_info(g, ix, top + ph + fontpx[F_SMALL], iw);
      }
      draw_list(tab, sel, ix, ly, iw, bottom - ly);
   }
   draw_footer(g);
}

/* ---- modal menus, drawn over the main screen ---- */
static int cur_tab, cur_sel;

static const char *menu_note;   /* small print under a menu */
static const char *const *menu_notes;  /* 0.2: small print for each item instead */
static int menu_lr;             /* 0.2: Left/Right return the item too, with menu_dir -1 / +1 */
static int menu_dir;            /* 0.2: how the last item was chosen: 0 = B1, -1 Left, +1 Right */

static int menu(const char *title, const char **items, int nitems, int sel)
{
   int dirty = 1;
   for (;;) {
      int a, i;
      if (gen_poll()) dirty = 1;
      if (dl_poll()) dirty = 1;
      if (dirty) {
         int fi = F_MED, chrome = text_h(F_BIG) * 2 + text_h(F_TINY) * (menu_note || menu_notes ? 4 : 2);
         int pw = W >= H ? W * 52 / 100 : W * 86 / 100, rowh = text_h(fi) * 3 / 2;
         /* r14: long menus fit the screen: tighter rows, then a smaller font */
         if (rowh * nitems + chrome > H * 95 / 100) rowh = (H * 95 / 100 - chrome) / nitems;
         if (rowh < text_h(fi) * 21 / 20) { fi = F_SMALL; rowh = text_h(fi) * 3 / 2; }
         if (rowh * nitems + chrome > H * 95 / 100) rowh = (H * 95 / 100 - chrome) / nitems;
         if (rowh < text_h(fi)) rowh = text_h(fi);
         {  /* widen the panel for long items, up to nearly the full screen */
            int k, need = 0;
            for (k = 0; k < nitems; k++) { int tw = text_w(fi, items[k]) + text_w(fi, "  "); if (tw > need) need = tw; }
            if (menu_notes)                     /* 0.2: room for each item's note too */
               for (k = 0; k < nitems; k++) if (menu_notes[k]) { int tw = text_w(F_TINY, menu_notes[k]) * 9 / 10; if (tw > need) need = tw; }
            need = need * 10 / 9 + W / 25 + W / 20;
            if (need > pw) pw = need < W * 94 / 100 ? need : W * 94 / 100;
         }
         int ph = rowh * nitems + chrome, px = (W - pw) / 2, py = (H - ph) / 2;
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 150);
         panel(px, py, pw, ph, 0x0c1226, 235);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, title, W / 2, py + text_h(F_BIG) / 3, 0xf6c445, 255, 1, 1);
         for (i = 0; i < nitems; i++) {
            int y = py + text_h(F_BIG) * 3 / 2 + i * rowh;
            if (i == sel) {
               SDL_Rect r = { px + pw / 20, y, pw * 9 / 10, rowh };
               SDL_SetTextureColorMod(bar_tex, 0x3a, 0x5b, 0xd8);
               SDL_SetTextureAlphaMod(bar_tex, 220);
               SDL_RenderCopy(ren, bar_tex, NULL, &r);
               fill(r.x, r.y, W / 220 + 2, r.h, 0xf6c445, 255);
            }
            {
               char fit[160];
               text_fit(fi, items[i], pw * 9 / 10 - W / 50 - W / 100, fit, sizeof fit);
               text_draw(fi, fit, px + pw / 20 + W / 50, y + (rowh - text_h(fi)) / 2, i == sel ? 0xffffff : 0xb8c0d8, 255, 0, i == sel);
            }
         }
         {
            const char *note = menu_notes ? menu_notes[sel] : menu_note;
            if (note && *note) {
               char fit[300];
               text_fit(F_TINY, note, pw * 19 / 20, fit, sizeof fit);
               text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 7 / 2, menu_notes ? 0x9aa6c8 : 0x6f7a98, 230, 1, 0);
            }
         }
         text_draw(F_TINY, menu_lr ? "Left / Right: change     B1: next     B2 / Esc: back" : "B1: select     B2 / Esc: back",
                   W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 220, 1, 0);
         end_frame();
         dirty = 0;
      }
      a = wait_action();
      if (!running) return -1;
      if (a == A_NONE) { SDL_Delay(15); continue; }
      dirty = 1;
      if (a == A_UP) sel = (sel + nitems - 1) % nitems;
      else if (a == A_DOWN) sel = (sel + 1) % nitems;
      else if (a == A_OK) { menu_dir = 0; return sel; }
      else if (menu_lr && (a == A_LEFT || a == A_RIGHT)) { menu_dir = a == A_LEFT ? -1 : 1; return sel; }
      else if (a == A_OPT || a == A_BACK || a == A_MENU) return -1;
   }
}

/* ---- r33: rename a game - the name shown in the menu's list, title and
        screensaver.  An on-screen keyboard for the pad (no keyboard needed),
        and typing works too when a keyboard is plugged in.  Kept in fe.cfg
        as "title <rom> <name>"; the catalogue's name is never changed. ---- */
#define NAME_MAX_LEN 48
/* 0.2: the on-screen keyboard on its own, for game names and folder names.
   buf (at least maxlen + 1 bytes) holds the text going in and coming out;
   the fourth action key puts back orig, labelled origlabel.  Returns 1 if
   the player chose Save, 0 for Cancel. */
static int text_entry(const char *title, const char *info, char *buf, int maxlen, const char *orig, const char *origlabel)
{
   static const char *rows[6] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz",
                                  "0123456789.,-", "':!?&()/+#_\"@" };
   const char *acts[6] = { "Space", "Delete", "Clear", origlabel, "Save", "Cancel" };
   enum { K_SPACE, K_DEL, K_CLEAR, K_ORIG, K_SAVE, K_CANCEL };
   int r = 0, c = 0, dirty = 1, result = -1;
   text_mode = 1;
   while (result < 0) {
      int a, act = -1;
      if (gen_poll()) dirty = 1;
      if (dl_poll()) dirty = 1;
      if (dirty) {
         int pw = W >= H ? W * 80 / 100 : W * 94 / 100, kw = pw * 92 / 100 / 13, kh = text_h(F_MED) * 13 / 10;
         int gap = kh / 8 + 1, boxh = text_h(F_MED) * 3 / 2;
         int ph = text_h(F_BIG) * 3 / 2 + text_h(F_TINY) * 2 + boxh + gap * 3 + (kh + gap) * 7 + text_h(F_TINY) * 3;
         int px = (W - pw) / 2, py = (H - ph) / 2, gx = px + (pw - kw * 13) / 2, y, i, j;
         char line[200], fit[200];
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 150);
         panel(px, py, pw, ph, 0x0c1226, 250);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, title, W / 2, py + text_h(F_BIG) / 4, 0xf6c445, 255, 1, 1);
         y = py + text_h(F_BIG) * 3 / 2;
         text_fit(F_TINY, info, pw * 92 / 100, fit, sizeof fit);
         text_draw(F_TINY, fit, W / 2, y, 0x8890a8, 230, 1, 0);
         y += text_h(F_TINY) * 2;
         /* the name so far, with a cursor */
         panel(gx, y, kw * 13, boxh, 0x05070f, 255);
         frame_rect(gx, y, kw * 13, boxh, 0xf6c445, 220, 2);
         snprintf(line, sizeof line, "%s_", buf);
         {  /* show the end of a long name */
            const char *t = line;
            while (*t && text_w(F_MED, t) > kw * 13 - W / 40) t++;
            text_draw(F_MED, t, gx + W / 80, y + (boxh - text_h(F_MED)) / 2, 0xffffff, 255, 0, 0);
         }
         snprintf(line, sizeof line, "%d/%d", (int)strlen(buf), maxlen);
         text_draw(F_TINY, line, gx + kw * 13, y + boxh + gap / 2, 0x6f7a98, 220, 2, 0);
         y += boxh + gap * 3;
         for (i = 0; i < 7; i++, y += kh + gap) {
            int n = i < 6 ? 13 : 6, w = i < 6 ? kw : kw * 13 / 6;
            for (j = 0; j < n; j++) {
               int x = gx + j * w, on = (i == r && j == c);
               char k[16];
               if (i < 6) { k[0] = rows[i][j]; k[1] = 0; } else snprintf(k, sizeof k, "%s", acts[j]);
               panel(x + gap / 2, y, w - gap, kh, on ? 0x3a5bd8 : i < 6 ? 0x18213f : 0x22305a, on ? 255 : 230);
               if (on) frame_rect(x + gap / 2, y, w - gap, kh, 0xf6c445, 255, 2);
               {
                  int kf = i < 6 ? F_MED : text_w(F_SMALL, "Original") <= w - gap * 3 ? F_SMALL : F_TINY;   /* narrow screens */
                  if (i == 6 && text_w(kf, k) > w - gap * 3) kf = F_TINY;
                  text_draw(kf, k, x + w / 2, y + (kh - text_h(kf)) / 2, on ? 0xffffff : i < 6 ? 0xd8dce8 : 0xf0d890, 255, 1, 0);
               }
            }
         }
         {
            const char *help = "B1: type the key    B2: delete    START: save    EXIT / Esc: cancel    or type on a keyboard";
            if (text_w(F_TINY, help) > pw * 95 / 100) help = "B1: type   B2: delete   START: save   EXIT: cancel";
            text_fit(F_TINY, help, pw * 95 / 100, fit, sizeof fit);
         }
         text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 220, 1, 0);
         end_frame();
         dirty = 0;
      }
      a = wait_action();
      if (!running) break;
      if (a == A_NONE) { SDL_Delay(15); continue; }
      dirty = 1;
      switch (a) {
      case A_LEFT:  c = r < 6 ? (c + 12) % 13 : (c + 5) % 6; break;
      case A_RIGHT: c = r < 6 ? (c + 1) % 13 : (c + 1) % 6; break;
      case A_UP:
         if (r == 6) { r = 5; c = c * 13 / 6 + 1; if (c > 12) c = 12; }
         else if (r == 0) { r = 6; c = c * 6 / 13; }
         else r--;
         break;
      case A_DOWN:
         if (r == 5) { r = 6; c = c * 6 / 13; }
         else if (r == 6) { r = 0; c = c * 13 / 6 + 1; if (c > 12) c = 12; }
         else r++;
         break;
      case A_OK:
         if (r < 6) { text_char = rows[r][c]; a = A_CHAR; }
         else act = c;
         break;
      case A_OPT: case A_BACK: case A_DEL: act = K_DEL; break;
      case A_TAB: case A_SAVE: act = K_SAVE; break;
      case A_MENU: act = K_CANCEL; break;
      default: break;
      }
      if (a == A_CHAR || act == K_SPACE) {
         size_t n = strlen(buf);
         char ch = a == A_CHAR ? text_char : ' ';
         if ((int)n < maxlen && (ch != ' ' || (n && buf[n - 1] != ' '))) { buf[n] = ch; buf[n + 1] = 0; }
      }
      else if (act == K_DEL) { size_t n = strlen(buf); if (n) buf[n - 1] = 0; }
      else if (act == K_CLEAR) buf[0] = 0;
      else if (act == K_ORIG) snprintf(buf, (size_t)maxlen + 1, "%s", orig);
      else if (act == K_CANCEL) result = 0;
      else if (act == K_SAVE) result = 1;
   }
   text_mode = 0;
   if (result > 0) {                   /* no spaces at either end */
      char *t = buf;
      size_t n;
      while (*t == ' ') t++;
      memmove(buf, t, strlen(t) + 1);
      n = strlen(buf);
      while (n && buf[n - 1] == ' ') buf[--n] = 0;
   }
   return result > 0;
}

static int rename_screen(GAME *g)
{
   char buf[NAME_MAX_LEN + 1], info[200];
   const char *t;
   snprintf(buf, sizeof buf, "%s", g->desc);
   snprintf(info, sizeof info, "ROM set %s%soriginal name: %s", g->name, use_ttf ? "   \xc2\xb7   " : " - ", g->orig);
   if (!text_entry("Rename game", info, buf, NAME_MAX_LEN, g->orig, "Original")) return 0;
   t = *buf ? buf : g->orig;            /* an empty name: back to the original */
   if (!strcmp(t, g->desc)) return 0;
   snprintf(g->desc, sizeof g->desc, "%s", t);
   say(0, strcmp(g->desc, g->orig) ? "Renamed: %s" : "Back to the original name: %s", g->desc);
   return 1;
}

static void options_screen(GAME *g)
{
   static const char *orient[4] = { "Auto (upright on a TV)", "Original rotation", "Rotate left", "Rotate right" };
   GOPT *o = getopt_for(g->name, 1);
   int sel = 0;
   char items[15][96];
   const char *ip[15];
   read_joy_defaults();
   for (;;) {
      int i, four = effective_fourway(g->name, o);
      snprintf(items[0], 96, "Picture: %s", orient[o->orient & 3]);
      {  /* r36: "default" says what it comes to, e.g. "default (off)" */
         char t[48], d[48], v[16];
         if (set_scanall < 0) snprintf(d, sizeof d, "default (%s)", scan_vcfg(v, sizeof v));
         else snprintf(d, sizeof d, "as all games (%s)", scan_text(set_scanall, v, sizeof v, ""));
         snprintf(items[1], 96, "Scanlines: %s", scan_text(o->scan, t, sizeof t, d));
      }
      if (o->fskip < 0) snprintf(items[2], 96, "Frame skip: default");
      else snprintf(items[2], 96, "Frame skip: %d", o->fskip);
      snprintf(items[3], 96, "Smoothing: %s", o->smooth < 0 ? "default" : o->smooth ? "on" : "off");
      snprintf(items[4], 96, "Speed: %d%%%s", o->speed, o->speed == 100 ? " (arcade)" : "");
      /* r23: 4-way joystick and turn assist, per game */
      if (o->joy < 0) snprintf(items[5], 96, "Joystick: default (%s)", default_fourway(g->name) ? "4-way" : "8-way");
      else snprintf(items[5], 96, "Joystick: %s", o->joy ? "4-way" : "8-way");
      {
         char v[48];
         int ta = o->assist >= 0 ? o->assist : vcfg_turnassist;
         if (ta <= 0) snprintf(v, sizeof v, "off");
         else snprintf(v, sizeof v, "%d", ta);                       /* 0-50 */
         if (o->assist < 0) snprintf(items[6], 96, "Turn assist: default (%s)%s", v, four ? "" : " - 4-way only");
         else snprintf(items[6], 96, "Turn assist: %s%s", v, four ? "" : " - 4-way only");
      }
      {  /* r39: sound while nobody is playing */
         const char *dflt = set_attractall >= 0 ? (set_attractall ? "as all games (on)" : "as all games (off)")
                                                : (vcfg_attract ? "default (on)" : "default (off)");
         snprintf(items[7], 96, "Attract sound: %s", o->asnd < 0 ? dflt : o->asnd ? "on" : "off");
      }
      snprintf(items[8], 96, "Start this game at boot: %s", strcmp(set_autostart, g->name) ? "no" : "yes");
      snprintf(items[9], 96, "Download screenshot");
      snprintf(items[10], 96, "Make a new screenshot from the game");
      {
         char hp[300];
         snprintf(hp, sizeof hp, "hi/%s.hi", g->name);
         snprintf(items[11], 96, "%s", exists(hp) ? "Reset high scores" : "Reset high scores (none saved yet)");
      }
      if (strcmp(g->desc, g->orig)) snprintf(items[12], 96, "Rename (original: %s)", g->orig);   /* r33 */
      else snprintf(items[12], 96, "Rename");
      snprintf(items[13], 96, "Swap Buttons 1 & 2: %s", o->swap12 ? "on" : "off");
      snprintf(items[14], 96, "Done");
      for (i = 0; i < 15; i++) ip[i] = items[i];
      menu_note = "4-way ignores d-pad diagonals. Turn assist 0-50: how long a quick tap still turns.";
      sel = menu(g->desc, ip, 15, sel);
      menu_note = NULL;
      if (sel < 0 || sel == 14) break;
      if (sel == 13) o->swap12 = !o->swap12;
      if (sel == 12) { if (rename_screen(g)) save_cfg(); continue; }
      if (sel == 7) o->asnd = o->asnd < 0 ? 0 : o->asnd == 0 ? 1 : -1;   /* default -> off -> on (r39) */
      if (sel == 5) o->joy = o->joy < 0 ? 1 : o->joy == 1 ? 0 : -1;        /* default -> 4-way -> 8-way */
      if (sel == 6) {
         static const int steps[] = { -1, 0, 10, 20, 30, 40, 50 };
         int k, ns = (int)(sizeof steps / sizeof steps[0]);
         for (k = 0; k < ns && steps[k] != o->assist; k++) ;
         o->assist = steps[(k + 1) % ns];
      }
      if (sel == 11) {                 /* r15: back to the game's own table next time */
         char hp[300];
         snprintf(hp, sizeof hp, "hi/%s.hi", g->name);
         if (unlink(hp) == 0) say(0, "High scores for %s reset", g->desc);
      }
      if (sel == 0) o->orient = (o->orient + 1) & 3;
      if (sel == 1) o->scan = scan_next(o->scan);
      if (sel == 2) o->fskip = o->fskip < 4 ? o->fskip + 1 : -1;
      if (sel == 3) o->smooth = o->smooth < 1 ? o->smooth + 1 : -1;
      if (sel == 4) {
         static const int steps[] = { 100, 98, 96, 94, 92, 90, 85, 80, 105, 110 };
         int k, ns = (int)(sizeof steps / sizeof steps[0]);
         for (k = 0; k < ns && steps[k] != o->speed; k++) ;
         o->speed = steps[(k + 1) % ns];
      }
      if (sel == 8) {
         if (strcmp(set_autostart, g->name)) snprintf(set_autostart, sizeof set_autostart, "%s", g->name);
         else set_autostart[0] = 0;
      }
      if (sel == 9) {
         int idx = gen_index(g->name);
         if (idx >= 0) {
            dl_failed[idx] = 0;
            dl_offline = 0;
            if (dl_game != idx) {
               int k;
               for (k = 0; k < dl_qn; k++) if (dl_queue[k] == idx) { memmove(dl_queue + k, dl_queue + k + 1, (size_t)(dl_qn - k - 1) * sizeof(int)); dl_qn--; break; }
               memmove(dl_queue + 1, dl_queue, (size_t)dl_qn * sizeof(int));
               dl_queue[0] = idx; dl_qn++;
               if (dl_total) dl_total++;
            }
            dl_poll();
         }
         break;
      }
      if (sel == 10 && g->have) {
         char p[300];
         int idx = gen_index(g->name), k;
         snprintf(p, sizeof p, "snaps/%s.ppm", g->name); unlink(p);
         for (k = 0; pic_exts[k]; k++) { snprintf(p, sizeof p, "snaps/%s.%s", g->name, pic_exts[k]); unlink(p); }
         snap_forget(g->name);
         if (idx >= 0) gen_failed[idx] = 0;
         if (gen_busy() < gen_jobs) gen_start(g);
         else if (gen_qn < MAXG && idx >= 0) gen_queue[gen_qn++] = idx;
         break;
      }
   }
   save_cfg();
}

/* ---- r14: screensaver.  After set_saver idle minutes on the main screen:
        a slideshow of the games' screenshots (a sharp picture over its own
        blurred copy, a new game every 8 s with a 1 s cross-fade and a small
        shift each time against burn-in), or the menu dimmed, or a blank
        screen.  Any key or button returns; that press does nothing else. ---- */
static void saver_slide(GAME *g, int alpha, int dx, int dy)
{
   SNAP *s = game_snap(g);
   SDL_Rect r;
   double sc;
   char fit[200];
   if (!s || alpha <= 0) return;
   if (s->blur) {                   /* blurred copy, covering the screen */
      sc = (double)W / s->w > (double)H / s->h ? (double)W / s->w : (double)H / s->h;
      r.w = (int)(s->w * sc); r.h = (int)(s->h * sc); r.x = (W - r.w) / 2; r.y = (H - r.h) / 2;
      SDL_SetTextureAlphaMod(s->blur, (Uint8)(alpha * 110 / 255));
      SDL_RenderCopy(ren, s->blur, NULL, &r);
      SDL_SetTextureAlphaMod(s->blur, 255);
   }
   sc = (double)(H * 78 / 100) / s->h;   /* the picture itself, crisp */
   if (s->w * sc > W * 9 / 10) sc = (double)(W * 9 / 10) / s->w;
   r.w = (int)(s->w * sc); r.h = (int)(s->h * sc);
   r.x = (W - r.w) / 2 + dx; r.y = (H - r.h) / 2 - text_h(F_BIG) / 2 + dy;
   fill(r.x + W / 120, r.y + W / 120, r.w, r.h, 0x000000, alpha * 140 / 255);   /* soft drop shadow */
   SDL_SetTextureAlphaMod(s->sharp, (Uint8)alpha);
   SDL_RenderCopy(ren, s->sharp, NULL, &r);
   SDL_SetTextureAlphaMod(s->sharp, 255);
   frame_rect(r.x, r.y, r.w, r.h, 0xc8d0e8, alpha * 120 / 255, 2);
   text_fit(F_BIG, g->desc, W * 9 / 10, fit, sizeof fit);
   text_draw(F_BIG, fit, W / 2 + dx, r.y + r.h + text_h(F_BIG) / 3, 0xf6c445, alpha, 1, 1);
}

static void screensaver(int tab, int sel)
{
   int pick[MAXG], np = 0, i, cur = -1, prev = -1, k = 0, style = set_saverstyle;
   int dx = 0, dy = 0, pdx = 0, pdy = 0, drawn = 0;
   Uint32 slide_at = 0;
   for (i = 0; i < ngames; i++)
      if (games[i].kind == 'S' && has_snap_file(&games[i])) pick[np++] = i;
   for (i = np - 1; i > 0; i--) { int j = rand() % (i + 1), t = pick[i]; pick[i] = pick[j]; pick[j] = t; }
   if (style == 0 && !np) style = 1;   /* no screenshots yet: dim instead */
   for (;;) {
      Uint32 now = SDL_GetTicks();
      int a, redraw = 0;
      gen_poll();
      dl_poll();
      a = wait_action();
      if (a != A_NONE || !running) break;
      if (style == 0) {
         if (cur < 0 || now - slide_at >= 8000) {
            prev = cur; pdx = dx; pdy = dy;
            cur = pick[k++ % np];
            if (k % np == 0) for (i = np - 1; i > 0; i--) { int j = rand() % (i + 1), t = pick[i]; pick[i] = pick[j]; pick[j] = t; }
            dx = (rand() % 41 - 20) * W / 1000; dy = (rand() % 41 - 20) * H / 1000;
            slide_at = now;
         }
         redraw = now - slide_at <= 1100 || !drawn;
         if (redraw) {
            int f = (int)(now - slide_at) * 255 / 1000;
            if (f > 255) f = 255;
            if (fast_anim) f = 255;
            begin_frame();
            if (prev >= 0 && f < 255) saver_slide(&games[prev], 255 - f, pdx, pdy);
            saver_slide(&games[cur], f, dx, dy);
            end_frame();
            drawn = 1;
         }
      } else if (!drawn) {
         begin_frame();
         if (style == 1) { draw_main(tab, sel); fill(0, 0, W, H, 0x000000, 215); }
         end_frame();
         drawn = 1;
      }
      if (!redraw) SDL_Delay(40);
   }
}

/* ---- r16: System > Configure joystick, in the manner of EmulationStation:
        press the button for each function in turn; hold any button for two
        seconds to skip one; keyboard Esc leaves without saving. ---- */
static void joystick_setup(void)
{
   int step = 0, i, nb[J_N], held = -1, skipped = 0, dirty = 1, finished = 0;
   Uint32 held_at = 0, done_at = 0;
   /* r27: no keyboard needed - two buttons pressed together go back a step,
      two buttons held together for 2 s leave without changing anything */
   Uint64 downmask = 0;
   int combo = 0;
   Uint32 combo_at = 0;
   char msg[200] = "";
   for (i = 0; i < J_N; i++) nb[i] = -1;
   {  /* let go of the button that opened this screen first */
      Uint32 t0 = SDL_GetTicks();
      for (;;) {
         SDL_Event e;
         int down = 0, k, b;
         while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) { set_exit_why(1, "SDL asked the menu to quit (SDL_QUIT event)"); running = 0; return; }
         if (quit_sig) { running = 0; return; }
         for (k = 0; k < njoys; k++)
            for (b = 0; b < SDL_JoystickNumButtons(joys[k]); b++) down |= SDL_JoystickGetButton(joys[k], b);
         if (!down || SDL_GetTicks() - t0 > 3000) break;
         SDL_Delay(20);
      }
   }
   while (running) {
      SDL_Event e;
      Uint32 now = SDL_GetTicks();
      {  /* test hook: VANTAGE_FE_JOYTEST="0,1,h,9" - presses (h = a 2 s hold;
            c = buttons 13+14 together briefly, C = held together 2 s) */
         static const char *jt; static int init, hold_btn = -1, hold2 = -1; static Uint32 hold_until, next_at;
         if (!init) { jt = getenv("VANTAGE_FE_JOYTEST"); init = 1; }
         if (jt && hold_btn >= 0 && now >= hold_until) {
            SDL_Event u; memset(&u, 0, sizeof u); u.type = SDL_JOYBUTTONUP; u.jbutton.button = (Uint8)hold_btn; SDL_PushEvent(&u);
            if (hold2 >= 0) { u.jbutton.button = (Uint8)hold2; SDL_PushEvent(&u); hold2 = -1; }
            hold_btn = -1; next_at = now + 100;
         } else if (jt && *jt && hold_btn < 0 && now >= next_at) {
            SDL_Event d; memset(&d, 0, sizeof d);
            d.type = SDL_JOYBUTTONDOWN;
            if (*jt == 'c' || *jt == 'C') {
               d.jbutton.button = 13; SDL_PushEvent(&d);
               d.jbutton.button = 14; hold_btn = 14; hold2 = 13;
               hold_until = now + (*jt == 'C' ? 2300 : 150); jt++;
            } else
            if (*jt == 'h') { d.jbutton.button = 15; hold_btn = 15; hold_until = now + 2200; jt++; }
            else { int v = atoi(jt); d.jbutton.button = (Uint8)v; hold_btn = v; hold_until = now + 80; while (*jt >= '0' && *jt <= '9') jt++; }
            if (*jt == ',') jt++;
            SDL_PushEvent(&d);
         }
      }
      if (quit_sig) { running = 0; return; }
      while (SDL_PollEvent(&e)) {
         switch (e.type) {
         case SDL_QUIT: set_exit_why(1, "SDL asked the menu to quit (SDL_QUIT event)"); running = 0; return;
         case SDL_KEYDOWN:
            if (e.key.keysym.sym == SDLK_ESCAPE) { say(0, "Joystick setup left unchanged"); return; }
            if (e.key.keysym.sym == SDLK_BACKSPACE && step > 0 && !finished) { step--; nb[step] = -1; msg[0] = 0; dirty = 1; }
            break;
         case SDL_JOYDEVICEADDED: {
            SDL_Joystick *j = SDL_JoystickOpen(e.jdevice.which);
            int k, dup = 0;
            for (k = 0; k < njoys; k++) if (joys[k] == j) dup = 1;
            if (j && !dup && njoys < 4) { joys[njoys] = j; joylive[njoys] = 0; joyopened[njoys] = now; njoys++; }
            else if (j && dup) SDL_JoystickClose(j);
            dirty = 1;
            break;
         }
         case SDL_JOYBUTTONDOWN:
            if (e.jbutton.button < 64) downmask |= (Uint64)1 << e.jbutton.button;
            if (!finished && (downmask & (downmask - 1))) {        /* r27: two at once */
               if (!combo) { combo = 1; combo_at = now; }
               held = -1; dirty = 1;
               break;
            }
            /* r26: a new press also replaces a button still counted as held, in
               case its release never arrived - the setup can't get stuck */
            if (!finished && !combo && (held < 0 || e.jbutton.button != held)) { held = e.jbutton.button; held_at = now; skipped = 0; dirty = 1; }
            break;
         case SDL_JOYBUTTONUP:
            if (e.jbutton.button < 64) downmask &= ~((Uint64)1 << e.jbutton.button);
            if (combo) {                     /* r27: a short two-button press = back a step */
               if (!downmask) {
                  combo = 0;
                  if (!finished && now - combo_at < 2000 && step > 0) { step--; nb[step] = -1; msg[0] = 0; }
                  dirty = 1;
               }
               break;
            }
            if (!finished && e.jbutton.button == held) {
               int b = held, k, used = -1;
               held = -1;
               dirty = 1;
               if (skipped) break;   /* that was a hold: the step was skipped */
               /* r25: the ordinary buttons must differ from each other; SHIFT may
                  share one (START, usually); the shifted functions must differ
                  from each other and from SHIFT, but may reuse ordinary buttons */
               if (step < J_HOT) { for (k = 0; k < step; k++) if (nb[k] == b) used = k; }
               else if (step > J_HOT) { for (k = J_HOT; k < step; k++) if (nb[k] == b) used = k; }
               if (used >= 0) {
                  if (used == J_HOT) snprintf(msg, sizeof msg, "Button %d is SHIFT itself - press another, or hold to skip", b);
                  else snprintf(msg, sizeof msg, "Button %d is already %s - press another, or hold to skip", b, jshort[used]);
               } else {
                  nb[step++] = b;
                  msg[0] = 0;
               }
            }
            break;
         }
      }
      if (combo && !finished && now - combo_at >= 2000) {   /* r27: two buttons held = cancel */
         say(0, "Joystick setup left unchanged");
         return;
      }
      if (!finished && held >= 0 && !skipped && now - held_at >= 2000 && step == J_HOT && nb[J_START] >= 0) {
         nb[step++] = nb[J_START];    /* r27: holding at SHIFT picks START */
         skipped = 1; msg[0] = 0; dirty = 1;
      }
      if (!finished && held >= 0 && !skipped && now - held_at >= 2000 && step == J_SEXIT &&
          nb[J_COIN] >= 0 && nb[J_COIN] != nb[J_HOT]) {
         nb[step++] = nb[J_COIN];     /* r27: holding at SHIFT + exit picks COIN (Select + Start) */
         skipped = 1; msg[0] = 0; dirty = 1;
      }
      if (!finished && held >= 0 && !skipped && now - held_at >= 2000 && step == J_B1) {
         /* r26: BUTTON 1 selects in the menu, so it can't be skipped: take the held button */
         int k, used = -1;
         for (k = 0; k < step; k++) if (nb[k] == held) used = k;
         if (used < 0) nb[step++] = held;
         skipped = 1;                 /* its release does nothing more */
         msg[0] = 0;
         dirty = 1;
      }
      if (!finished && held >= 0 && !skipped && now - held_at >= 2000) {   /* hold = skip */
         nb[step++] = -1;
         if (step == J_HOT + 1) while (step < J_N) nb[step++] = -1;   /* no SHIFT: no shifted functions */
         skipped = 1;
         msg[0] = 0;
         dirty = 1;
      }
      if (held >= 0 && !skipped) dirty = 1;   /* animate the hold bar */
      if (!finished && step >= J_N) {
         memcpy(jbtn, nb, sizeof jbtn);
         if (jcfg_save()) {
            jcfg = 1;
            say(0, nb[J_EXIT] < 0 && (nb[J_HOT] < 0 || nb[J_SEXIT] < 0)
                      ? "Saved - but no EXIT and no SHIFT + exit: games can only be left with a keyboard"
                      : "Joystick buttons saved (joystick.cfg)");
         } else
            say(1, "Couldn't save joystick.cfg (folder not writable?)");
         finished = 1;
         done_at = now;
         dirty = 1;
      }
      if (finished && now - done_at > 1500) return;
      if (dirty) {
         int pw = W >= H ? W * 70 / 100 : W * 92 / 100, rowh = text_h(F_SMALL) * 13 / 10;
         int ph = rowh * J_N + text_h(F_BIG) * 2 + text_h(F_MED) * 3 + text_h(F_TINY) * 4;
         int px = (W - pw) / 2, py = (H - ph) / 2, y, k;
         char line[240], fit[240];
         if (ph > H * 96 / 100) { rowh = (H * 96 / 100 - (ph - rowh * J_N)) / J_N; ph = H * 96 / 100; py = H * 2 / 100; }
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 170);
         panel(px, py, pw, ph, 0x0c1226, 250);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, "Configure joystick", W / 2, py + text_h(F_BIG) / 4, 0xf6c445, 255, 1, 1);
         y = py + text_h(F_BIG) * 5 / 4;
         if (njoys) snprintf(line, sizeof line, "%s%s", SDL_JoystickName(joys[0]) ? SDL_JoystickName(joys[0]) : "Joystick", njoys > 1 ? "  (and more: same buttons for all)" : "");
         else snprintf(line, sizeof line, "No joystick found - connect one now");
         text_fit(F_TINY, line, pw * 9 / 10, fit, sizeof fit);
         text_draw(F_TINY, fit, W / 2, y, 0x8fa0c8, 230, 1, 0);
         y += text_h(F_TINY) * 2;
         for (k = 0; k < J_N; k++) {
            int cur = (k == step && !finished);
            Uint32 col = k < step || finished ? 0xd8f0d8 : cur ? 0xffffff : 0x7a84a0;
            char val[40];
            if (k < step || finished) {
               if (nb[k] >= 0) snprintf(val, sizeof val, "button %d", nb[k]); else snprintf(val, sizeof val, "-");
            } else if (cur) snprintf(val, sizeof val, "?");
            else if (jcfg && jbtn[k] >= 0) snprintf(val, sizeof val, "(was %d)", jbtn[k]);
            else val[0] = 0;
            if (cur) fill(px + pw / 30, y, pw - pw / 15, rowh, 0x3a5bd8, 170);
            text_fit(F_SMALL, jlabel[k], pw * 70 / 100, fit, sizeof fit);
            text_draw(F_SMALL, fit, px + pw / 20, y + (rowh - text_h(F_SMALL)) / 2, col, 255, 0, cur);
            text_draw(F_SMALL, val, px + pw - pw / 20, y + (rowh - text_h(F_SMALL)) / 2, col, 255, 2, cur);
            y += rowh;
         }
         y += text_h(F_MED) / 2;
         if (finished) snprintf(line, sizeof line, "Saved.");
         else if (step == J_SEXIT && nb[J_COIN] >= 0 && nb[J_COIN] != nb[J_HOT])
            snprintf(line, sizeof line, "Press the button for SHIFT + exit game (hold: COIN)");
         else if (step > J_HOT)
            snprintf(line, sizeof line, "Press the button for SHIFT + %s", jshort[step]);
         else if (step == J_HOT)
            snprintf(line, sizeof line, nb[J_START] >= 0 ? "Press the button to use as SHIFT (hold: START)" : "Press the button to use as SHIFT (hold: no SHIFT)");
         else
            snprintf(line, sizeof line, "Press the button for %s", jshort[step]);
         text_fit(F_MED, line, pw * 9 / 10, fit, sizeof fit);
         text_draw(F_MED, fit, W / 2, y, 0xf6c445, 255, 1, 1);
         y += text_h(F_MED) * 3 / 2;
         if (held >= 0 && !skipped && !finished) {   /* hold-to-skip bar */
            int bw = pw * 6 / 10, f = (int)((now - held_at) * (Uint32)bw / 2000);
            if (f > bw) f = bw;
            fill(W / 2 - bw / 2, y, bw, text_h(F_TINY) / 2, 0x283050, 255);
            fill(W / 2 - bw / 2, y, f, text_h(F_TINY) / 2, 0xf6c445, 255);
         }
         y += text_h(F_TINY);
         if (msg[0]) {
            text_fit(F_TINY, msg, pw * 19 / 20, fit, sizeof fit);
            text_draw(F_TINY, fit, W / 2, y, 0xffb0a0, 255, 1, 0);
         }
         text_fit(F_TINY, combo ? "Keep holding both to cancel - let go to go back a step"
                              : "Hold a button 2 s: skip    Two buttons together: back    Hold two 2 s: cancel",
                  pw * 19 / 20, fit, sizeof fit);
         text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3 / 2, combo ? 0xf6c445 : 0x8890a8, 220, 1, 0);
         end_frame();
         dirty = 0;
      } else
         SDL_Delay(15);
   }
}

/* r27: System > SHIFT functions - see what each SHIFT combo does, and lock
   any of them out (e.g. reset at a party).  Locks go in joystick.cfg, so
   the games obey them too.  SHIFT + exit can't be locked while it's the pad's
   only way out of a game. */
static const char *btn_name(int b, char *buf, size_t n)
{
   static const int order[] = { J_START, J_COIN, J_B1, J_B2, J_B3, J_EXIT, J_PAUSE, J_VMENU };
   int i;
   if (b < 0) { snprintf(buf, n, "no button"); return buf; }
   for (i = 0; i < (int)(sizeof order / sizeof order[0]); i++)
      if (jbtn[order[i]] == b) { snprintf(buf, n, "%s", jshort[order[i]]); return buf; }
   snprintf(buf, n, "button %d", b);
   return buf;
}

static void shift_menu(void)
{
   char items[J_N][96], hb[32];
   const char *ip[J_N];
   int sel = 0;
   if (!jcfg) {
      say(0, "Use Configure joystick first - without it, START + COIN opens the System menu");
      return;
   }
   for (;;) {
      int k, n = 0;
      if (jbtn[J_HOT] < 0) snprintf(items[n], 96, "SHIFT: none set (Configure joystick to set one)");
      else snprintf(items[n], 96, "SHIFT is %s", btn_name(jbtn[J_HOT], hb, sizeof hb));
      n++;
      for (k = J_SEXIT; k < J_N; k++, n++) {
         char bb[32];
         if (jbtn[k] < 0) snprintf(items[n], 96, "%s:  not set", jshort[k]);
         else snprintf(items[n], 96, "SHIFT + %s  =  %s:  %s", btn_name(jbtn[k], bb, sizeof bb), jshort[k], jlock[k] ? "LOCKED" : "on");
      }
      snprintf(items[n++], 96, "Lock all except exit");
      snprintf(items[n++], 96, "Unlock all");
      snprintf(items[n++], 96, "Done");
      for (k = 0; k < n; k++) ip[k] = items[k];
      menu_note = "Locked combos do nothing, in the menu or in games.";
      sel = menu("SHIFT functions", ip, n, sel);
      menu_note = NULL;
      if (sel < 0 || sel == n - 1) return;
      if (sel == 0) continue;
      if (sel >= 1 && sel <= J_N - J_SEXIT) {
         k = J_SEXIT + sel - 1;
         if (jbtn[k] < 0) { say(0, "Not set - choose its button in Configure joystick"); continue; }
         if (k == J_SEXIT && !jlock[k] && jbtn[J_EXIT] < 0) {
            say(1, "Can't lock: with no EXIT button it's the only way out of a game from the pad");
            continue;
         }
         jlock[k] ^= 1;
      } else if (sel == n - 3) {
         for (k = J_SPAUSE; k < J_N; k++) jlock[k] = 1;
         jlock[J_SEXIT] = 0;
      } else if (sel == n - 2) {
         for (k = J_SEXIT; k < J_N; k++) jlock[k] = 0;
      }
      if (!jcfg_save()) say(1, "Couldn't save joystick.cfg (folder not writable?)");
   }
}

/* ---- 0.2: Emulator settings - every option in vantage.cfg, changed with
        the joystick.  Each change is written to vantage.cfg at once (only
        that line; comments and other lines are kept) and used from the next
        game.  Monitor rotation and pixel-perfect scaling are the same
        settings as in the System menu, so the two always agree. ---- */
enum { VO_BOOL, VO_NUM, VO_LIST, VO_DIR };
enum { VG_PIC, VG_SND, VG_SPEED, VG_CTL, VG_DIR, VG_OTHER, VG_N };
static const char *const vgroup[VG_N] = { "Picture", "Sound", "Speed and timing", "Controls and high scores", "Folders", "Other settings" };
typedef struct {
   const char *key, *label;
   int type, def, lo, hi, step;          /* VO_NUM: lo..hi in steps */
   const int *vals; const char *const *names; int nv;   /* VO_LIST */
   const char *unit, *tdef, *note;
   int group;
} VOPT;
static const int vl_rot[] = { 0, 90, 180, 270 }, vl_lvl[] = { 25, 50, 75, 100 }, vl_01[] = { 0, 1 };
static const int vl_srate[] = { 11025, 22050, 44100 }, vl_arate[] = { 22050, 44100, 48000 }, vl_pace[] = { 0, 1, 2 };
static const int vl_joy[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static const char *const vn_card[] = { "silent", "on (SDL audio)" };
static const char *const vn_onoff[] = { "off", "on" };
static const char *const vn_pace[] = { "auto", "60 Hz timer", "display vsync" };
static const char *const vn_joy[] = { "none", "2 buttons", "4 buttons", "6 buttons", "8 buttons", "SideWinder", "GamePad Pro", "PSX pad" };
#define VBOOL(k, l, d, n, g)            { k, l, VO_BOOL, d, 0, 1, 1, 0, 0, 0, "", 0, n, g }
#define VNUM(k, l, d, lo, hi, st, u, n, g) { k, l, VO_NUM, d, lo, hi, st, 0, 0, 0, u, 0, n, g }
#define VLIST(k, l, d, v, nm, u, n, g)  { k, l, VO_LIST, d, 0, 0, 0, v, nm, (int)(sizeof v / sizeof v[0]), u, 0, n, g }
#define VDIR(k, l, d, n)                { k, l, VO_DIR, 0, 0, 0, 0, 0, 0, 0, "", d, n, VG_DIR }
static const VOPT vopts[] = {
   VBOOL("fullscreen", "Fullscreen", 1, "Off: a window, when running on a desktop.", VG_PIC),
   VBOOL("pixelperfect", "Pixel-perfect scaling", 0, "Whole-number sizes only: even lines, but often a smaller picture.", VG_PIC),
   VBOOL("smooth", "Smoothing", 0, "Bilinear filtering when the picture is scaled. A game's own options win.", VG_PIC),
   VBOOL("aspect", "4:3 arcade monitor shape", 1, "Off: square pixels.", VG_PIC),
   VLIST("rotdisplay", "Monitor rotation", 0, vl_rot, 0, "\xc2\xb0", "Turns the whole picture, for a cabinet with a rotated screen.", VG_PIC),
   VBOOL("vsync", "VSync", 1, "Tear-free picture; turns itself off on screens that aren't 60 Hz.", VG_PIC),
   VBOOL("scanlines", "Scanlines", 0, "Dark gaps between the lines, like an arcade monitor.", VG_PIC),
   VLIST("scanlevel", "Scanline strength", 25, vl_lvl, 0, "%", "25 = light, 100 = black gaps.", VG_PIC),
   VBOOL("origrotate", "Original rotation", 0, "Draw games as the arcade board did (for a monitor on its side).", VG_PIC),
   VBOOL("ror", "Rotate right", 0, "Turn games a quarter right.", VG_PIC),
   VBOOL("rol", "Rotate left", 0, "Turn games a quarter left.", VG_PIC),
   VBOOL("scale", "Scale tall games to fit", 0, "Squeeze tall vertical games onto the screen.", VG_PIC),
   VBOOL("crop", "Crop tall games to fit", 0, "Cut the edges of tall vertical games to fit the screen.", VG_PIC),
   VBOOL("background", "Background graphics", 1, "Backgrounds in games that have them.", VG_PIC),
   VLIST("soundcard", "Sound", 1, vl_01, vn_card, "", "Silent turns all sound off.", VG_SND),
   VNUM("vol", "Volume", 15, 0, 15, 1, "", "0 to 15.", VG_SND),
   VBOOL("soundpace", "Sound paces the game", 1, "About 58.8 frames/s, as DOS VAntAGE. Off: exactly 60, locked to the screen.", VG_SND),
   VLIST("soundfilter", "Cabinet speaker filter", 1, vl_01, vn_onoff, "", "A gentle low-pass, like an arcade cabinet's amplifier and speaker.", VG_SND),
   VLIST("samplerate", "Sample rate", 22050, vl_srate, 0, " Hz", "The rate the sound chips are made at. Lower is lighter on a Pi Zero.", VG_SND),
   VLIST("audiorate", "Sound device rate", 48000, vl_arate, 0, " Hz", "48000 suits HDMI and the headphone jack.", VG_SND),
   VBOOL("attractsound", "Attract-mode sound", 1, "Off: silent until COIN or START. A game's own options win.", VG_SND),
   VBOOL("throttle", "Throttle", 1, "Hold games to arcade speed. Off: as fast as the Pi can go.", VG_SPEED),
   VNUM("speed", "Game speed", 100, 50, 200, 5, "%", "100 = arcade speed. A game's own options win.", VG_SPEED),
   VLIST("pacing", "Frame pacing", 0, vl_pace, vn_pace, "", "Auto: the screen paces games on a 60 Hz display, else a timer.", VG_SPEED),
   VBOOL("autoskip", "Skip late frames", 1, "Skip drawing a late frame (up to 3 in a row) to keep full speed.", VG_SPEED),
   VNUM("frameskip", "Frame skip", 0, 0, 11, 1, "", "Frames not drawn, 0 to 11. A game's own options win.", VG_SPEED),
   VBOOL("fourway", "4-way joystick in maze games", 0, "On: Pac-Man and the other maze games take one direction at a time.", VG_CTL),
   VBOOL("fourwayall", "4-way joystick in every game", 0, "4-way in all games, not only the maze games.", VG_CTL),
   VNUM("turnassist", "Turn assist", 20, 0, 50, 5, "", "How long a quick d-pad turn is remembered (0 = off, as the arcade).", VG_CTL),
   VBOOL("trackball", "Trackball", 1, "A USB trackball or mouse moves the menu and player 1 in every game; the joystick wins.", VG_CTL),
   VNUM("tballspeed", "Trackball speed", 100, 25, 400, 25, "%", "How far a roll of the ball goes. 100 = normal.", VG_CTL),
   VBOOL("hiscore", "Keep high scores", 1, "Save each game's high score table between sessions.", VG_CTL),
   VDIR("rompath", "ROM sets", "roms", "Where the ROM zips are. The menu looks there too."),
   VDIR("samples", "Samples", "sounds", "Where MAME-style sample sets are."),
   VDIR("snap", "F12 screenshots", "snapshot", "Where F12 saves screenshots taken in a game."),
   VBOOL("precalc", "Precalculated graphics", 0, "Write precalculated graphics files for the games that use them.", VG_OTHER),
   VBOOL("vesa", "VESA video modes", 1, "Original DOS setting; no effect on the Pi.", VG_OTHER),
   VBOOL("vertscan", "Vertical scanlines", 0, "Original DOS setting; no effect on the Pi.", VG_OTHER),
   VBOOL("arcade", "Arcade monitor mode", 0, "Original DOS setting; no effect on the Pi.", VG_OTHER),
   VNUM("centerx", "Centre screen, across", 0, -32, 32, 1, "", "Original DOS setting; no effect on the Pi.", VG_OTHER),
   VNUM("centery", "Centre screen, down", 0, -32, 32, 1, "", "Original DOS setting; no effect on the Pi.", VG_OTHER),
   VLIST("joy", "Joystick type", 0, vl_joy, vn_joy, "", "Original DOS setting; the Pi finds pads itself.", VG_OTHER),
   { 0 }
};

/* "key = value" lines of vantage.cfg, the key matched exactly, as the
   emulator reads them */
static int vcfg_keyis(const char *line, const char *key)
{
   size_t n = strlen(key);
   while (*line == ' ' || *line == '\t') line++;
   if (*line == '#' || strncasecmp(line, key, n)) return 0;
   line += n;
   while (*line == ' ' || *line == '\t') line++;
   return *line == '=';
}
static int vcfg_get(const char *key, char *out, size_t n)
{
   FILE *f = fopen("vantage.cfg", "r");
   char line[600];
   int found = 0;
   if (!f) return 0;
   while (fgets(line, sizeof line, f)) {
      char *v;
      if (!vcfg_keyis(line, key)) continue;
      v = strchr(line, '=') + 1;
      while (*v == ' ' || *v == '\t') v++;
      trim(v);
      snprintf(out, n, "%s", v);         /* the last one counts, as in the emulator */
      found = 1;
   }
   fclose(f);
   return found;
}
/* change one line, keeping the rest of the file; written to a new file
   first, so a power cut can't leave half a vantage.cfg */
static int vcfg_put(const char *key, const char *val, const char *comment)
{
   FILE *f = fopen("vantage.cfg", "r"), *o = fopen("vantage.cfg.new", "w");
   char line[600];
   int done = 0, ok;
   if (!o) { if (f) fclose(f); return 0; }
   if (f) {
      while (fgets(line, sizeof line, f)) {
         size_t n = strlen(line);
         if (vcfg_keyis(line, key)) {
            if (!done) fprintf(o, "%s=%s\n", key, val);   /* a second copy goes */
            done = 1;
            continue;
         }
         fputs(line, o);
         if (n && line[n - 1] != '\n') fputc('\n', o);
      }
      fclose(f);
   }
   if (!done) fprintf(o, "\n#%s\n%s=%s\n", comment, key, val);
   ok = fflush(o) == 0 && fsync(fileno(o)) == 0;
   if (fclose(o) != 0) ok = 0;
   if (!ok || rename("vantage.cfg.new", "vantage.cfg") != 0) { unlink("vantage.cfg.new"); return 0; }
   return 1;
}

static const VOPT *vopt_find(const char *key)
{
   int i;
   for (i = 0; vopts[i].key; i++) if (!strcmp(vopts[i].key, key)) return &vopts[i];
   return &vopts[0];
}
static int vopt_val(const VOPT *o)
{
   char v[64];
   if (!strcmp(o->key, "rotdisplay")) return set_rotdisplay;       /* the System menu's */
   if (!strcmp(o->key, "pixelperfect")) return set_pixelperfect;
   if (!vcfg_get(o->key, v, sizeof v)) return o->def;
   if (o->type == VO_BOOL) return !strcasecmp(v, "yes");             /* as the emulator: anything else is no */
   return atoi(v);
}
static void vopt_text(const VOPT *o, int v, char *out, size_t n)
{
   int i;
   if (o->type == VO_BOOL) { snprintf(out, n, "%s", v ? "on" : "off"); return; }
   if (o->type == VO_LIST && o->names)
      for (i = 0; i < o->nv; i++) if (o->vals[i] == v) { snprintf(out, n, "%s", o->names[i]); return; }
   snprintf(out, n, "%d%s", v, o->unit);
}
static int vopt_store(const VOPT *o, int v)
{
   char s[32];
   if (!strcmp(o->key, "rotdisplay")) { set_rotdisplay = v; save_cfg(); }
   if (!strcmp(o->key, "pixelperfect")) { set_pixelperfect = v; save_cfg(); }
   if (o->type == VO_BOOL) snprintf(s, sizeof s, "%s", v ? "yes" : "no");
   else snprintf(s, sizeof s, "%d", v);
   return vcfg_put(o->key, s, o->label);
}
static int list_stale;          /* the game list needs building again (ROM folder changed) */
static void vopt_folder(const VOPT *o)
{
   char cur[101], info[200];
   struct stat st;
   if (!vcfg_get(o->key, cur, sizeof cur) || !*cur) snprintf(cur, sizeof cur, "%s", o->tdef);
   snprintf(info, sizeof info, "%s%sa folder name, or a path such as /media/usb/roms%sdefault: %s", o->label,
            use_ttf ? "   \xc2\xb7   " : " - ", use_ttf ? "   \xc2\xb7   " : " - ", o->tdef);
   if (!text_entry(o->label, info, cur, 100, o->tdef, "Default")) return;
   if (!*cur) snprintf(cur, sizeof cur, "%s", o->tdef);
   if (!vcfg_put(o->key, cur, o->label)) { say(1, "Couldn't save vantage.cfg (folder not writable?)"); return; }
   if (!strcmp(o->key, "snap")) snprintf(snap_dir, sizeof snap_dir, "%s", cur);
   if (!strcmp(o->key, "rompath")) {
      int i;
      snprintf(rom_dir, sizeof rom_dir, "%s", cur);
      for (i = 0; i < ngames; i++)
         if (games[i].kind == 'S') games[i].have = roms_present(games[i].name) || (games[i].parent[0] && roms_present(games[i].parent));
      list_stale = 1;
   }
   if (stat(cur, &st) != 0 || !S_ISDIR(st.st_mode)) say(1, "Saved, but there's no folder %s yet", cur);
   else say(0, "%s: %s", o->label, cur);
}
/* Left/Right step one value and stop at the ends; B1 steps on and goes
   round, so B1 alone reaches every value */
static void vopt_change(const VOPT *o, int dir)
{
   int v = vopt_val(o), nv = v;
   if (o->type == VO_DIR) { vopt_folder(o); return; }
   if (o->type == VO_BOOL) nv = !v;
   else if (o->type == VO_LIST) {
      int i, at = -1;
      for (i = 0; i < o->nv; i++) if (o->vals[i] == v) at = i;
      if (at < 0) { for (i = 0; i < o->nv && o->vals[i] < v; i++) ; at = dir < 0 ? i : i - 1; }  /* a value set by hand */
      at += dir < 0 ? -1 : 1;
      if (dir == 0) at = (at + o->nv) % o->nv;
      else if (at < 0 || at >= o->nv) return;
      nv = o->vals[at];
   } else {
      int b = v - (((v - o->lo) % o->step) + o->step) % o->step;   /* round onto a step */
      nv = dir < 0 ? (b < v ? b : v - o->step) : b + o->step;
      if (dir == 0 && nv > o->hi) nv = o->lo;
      if (nv < o->lo) nv = o->lo;
      if (nv > o->hi) nv = o->hi;
   }
   if (nv == v) return;
   if (!vopt_store(o, nv)) say(1, "Couldn't save vantage.cfg (folder not writable?)");
}

static void vcfg_group(int grp)
{
   static char items[24][128], notes[24][200];
   const char *ip[25], *np[25];
   int idx[24], n = 0, sel = 0, i;
   for (i = 0; vopts[i].key && n < 24; i++) if (vopts[i].group == grp) idx[n++] = i;
   for (;;) {
      read_joy_defaults();
      for (i = 0; i < n; i++) {
         const VOPT *o = &vopts[idx[i]];
         char vt[64], dt[64];
         const char *over = NULL;
         if (o->type == VO_DIR) {
            if (!vcfg_get(o->key, vt, sizeof vt) || !*vt) snprintf(vt, sizeof vt, "%s", o->tdef);
            snprintf(dt, sizeof dt, "%s", o->tdef);
         } else {
            vopt_text(o, vopt_val(o), vt, sizeof vt);
            vopt_text(o, o->def, dt, sizeof dt);
         }
         if ((!strcmp(o->key, "scanlines") || !strcmp(o->key, "scanlevel")) && set_scanall >= 0) over = "Scanlines, all games";
         if (!strcmp(o->key, "attractsound") && set_attractall >= 0) over = "Attract sound, all games";
         snprintf(items[i], sizeof items[i], "%s: %s%s", o->label, vt, over ? "  (overridden)" : "");
         if (over) snprintf(notes[i], sizeof notes[i], "System > %s is set, so it wins: choose \"as vantage.cfg\" there to use this.", over);
         else snprintf(notes[i], sizeof notes[i], "%s  Default: %s.", o->note, dt);
         ip[i] = items[i];
         np[i] = notes[i];
      }
      ip[n] = "Back";
      np[n] = "";
      menu_lr = 1;
      menu_notes = np;
      sel = menu(vgroup[grp], ip, n + 1, sel);
      menu_lr = 0;
      menu_notes = NULL;
      if (sel < 0 || sel == n) return;
      if (vopts[idx[sel]].type == VO_DIR && menu_dir) continue;   /* folders open with B1 only */
      vopt_change(&vopts[idx[sel]], menu_dir);
   }
}

static void vcfg_reset(void)
{
   static const char *yn[2] = { "No, keep them", "Yes, back to the defaults" };
   int i, ok = 1;
   char line[600];
   FILE *f, *o;
   menu_note = "Monitor rotation is kept. The old file is kept as vantage.cfg.old";
   i = menu("Reset vantage.cfg settings?", yn, 2, 0);
   menu_note = NULL;
   if (i != 1) return;
   if ((f = fopen("vantage.cfg", "r")) != NULL) {        /* a copy of the old settings */
      if ((o = fopen("vantage.cfg.old", "w")) != NULL) {
         while (fgets(line, sizeof line, f)) fputs(line, o);
         fclose(o);
      }
      fclose(f);
   }
   for (i = 0; vopts[i].key; i++) {
      const VOPT *v = &vopts[i];
      if (!strcmp(v->key, "rotdisplay")) continue;
      if (v->type == VO_DIR) ok &= vcfg_put(v->key, v->tdef, v->label);
      else ok &= vopt_store(v, v->def);
   }
   snprintf(snap_dir, sizeof snap_dir, "snapshot");
   if (strcmp(rom_dir, "roms")) {
      snprintf(rom_dir, sizeof rom_dir, "roms");
      for (i = 0; i < ngames; i++)
         if (games[i].kind == 'S') games[i].have = roms_present(games[i].name) || (games[i].parent[0] && roms_present(games[i].parent));
      list_stale = 1;
   }
   if (ok) say(0, "vantage.cfg settings are back to the defaults");
   else say(1, "Couldn't save vantage.cfg (folder not writable?)");
}

static void vcfg_menu(void)
{
   const char *items[VG_N + 2];
   int i, sel = 0;
   for (;;) {
      for (i = 0; i < VG_N; i++) items[i] = vgroup[i];
      items[VG_N] = "Reset all to defaults";
      items[VG_N + 1] = "Back";
      menu_note = "Saved in vantage.cfg at once and used from the next game.";
      sel = menu("Emulator settings", items, VG_N + 2, sel);
      menu_note = NULL;
      if (sel < 0 || sel == VG_N + 1) return;
      if (sel == VG_N) vcfg_reset();
      else vcfg_group(sel);
   }
}

/* 0.2: kiosk mode.  Locking is one confirmation; unlocking takes a code on
   the joystick (Up, Up, Down, Down, then B1), so a player pressing buttons
   can't undo it by accident.  Without the code: kiosk=0 in fe.cfg. */
static void kiosk_lock(void)
{
   static const char *yn[2] = { "No, keep the settings open", "Yes, lock the settings" };
   menu_note = "Only Return to games and this switch stay in the System menu.";
   if (menu("Turn on kiosk mode?", yn, 2, 0) == 1) {
      set_kiosk = 1;
      save_cfg();
      mlog("kiosk mode on");
      say(0, "Kiosk mode on: settings are locked");
   }
   menu_note = NULL;
}
static int kiosk_unlock(void)
{
   static const int code[5] = { A_UP, A_UP, A_DOWN, A_DOWN, A_OK };
   int at = 0, dirty = 1;
   Uint32 t0 = SDL_GetTicks();
   for (;;) {
      int a;
      if (dirty) {
         int pw = W >= H ? W * 52 / 100 : W * 86 / 100, ph = text_h(F_BIG) * 2 + text_h(F_MED) * 3 + text_h(F_TINY) * 3;
         int px = (W - pw) / 2, py = (H - ph) / 2;
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 150);
         panel(px, py, pw, ph, 0x0c1226, 235);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, "Settings are locked", W / 2, py + text_h(F_BIG) / 3, 0xf6c445, 255, 1, 1);
         text_draw(F_MED, "Enter the unlock code with the joystick", W / 2, py + text_h(F_BIG) * 2, 0xd8dce8, 255, 1, 0);
         text_draw(F_TINY, "B2 / Esc: back", W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 220, 1, 0);
         end_frame();
         dirty = 0;
      }
      a = wait_action();
      if (!running) return 0;
      if (a == A_NONE) {
         if (SDL_GetTicks() - t0 > 30000) return 0;   /* left alone: back to the games */
         SDL_Delay(15);
         continue;
      }
      t0 = SDL_GetTicks();
      if (a == A_OPT || a == A_BACK || a == A_MENU) return 0;
      if (a == code[at]) {
         if (++at == 5) {
            set_kiosk = 0;
            save_cfg();
            mlog("kiosk mode off (unlocked from the pad)");
            say(0, "Kiosk mode off: settings unlocked");
            return 1;
         }
      } else at = a == code[0] ? 1 : 0;
   }
}

static void system_menu(void)
{
   static const char *modes[4] = { "off", "make from the game", "download", "download, else make" };
   static const char *styles[3] = { "slideshow of screenshots", "dim the menu", "blank screen" };
   static const int mins[] = { 0, 1, 2, 5, 10, 15, 30, 60 };
   char rot[48], pp[80], as[80], dl[64], mk[64], sa[80], sv[64], ss[64], hl[64], at[80], t[48];
   const char *items[20];
   int sel = 0;
   for (;;) {
      if (set_kiosk) {                 /* 0.2: kiosk mode - nothing else shows */
         static const char *kitems[2] = { "Return to games", "Kiosk mode: on (settings locked)" };
         menu_note = NULL;
         sel = menu("System", kitems, 2, 0);
         if (sel == 1 && kiosk_unlock()) { sel = 0; continue; }
         return;
      }
      snprintf(rot, sizeof rot, "Monitor rotation: %d", set_rotdisplay);
      snprintf(pp, sizeof pp, "Pixel-perfect scaling: %s", set_pixelperfect ? "on (whole sizes, can be small)" : "off (fill the screen)");
      snprintf(as, sizeof as, "Auto screenshots: %s", modes[set_autosnaps & 3]);
      snprintf(dl, sizeof dl, "%s", dl_busy() ? "Stop downloading screenshots" : "Download screenshots for all games");
      snprintf(mk, sizeof mk, "%s", gen_busy() || gen_qn ? "Stop making screenshots" : "Make screenshots for all games");
      {
         char d[48], v[16];
         read_joy_defaults();
         snprintf(d, sizeof d, "as vantage.cfg (%s)", scan_vcfg(v, sizeof v));   /* r36 */
         snprintf(sa, sizeof sa, "Scanlines, all games: %s", scan_text(set_scanall, t, sizeof t, d));
      }
      if (set_saver) snprintf(sv, sizeof sv, "Screensaver: after %d minute%s", set_saver, set_saver == 1 ? "" : "s");
      else snprintf(sv, sizeof sv, "Screensaver: off");
      snprintf(ss, sizeof ss, "Screensaver style: %s", styles[set_saverstyle % 3]);
      snprintf(hl, sizeof hl, "Hide launch screen: %s", set_hidelaunch ? "on" : "off");
      snprintf(at, sizeof at, "Attract sound, all games: %s", set_attractall < 0 ? (vcfg_attract ? "as vantage.cfg (on)" : "as vantage.cfg (off)")
               : set_attractall ? "on" : "off (silent until COIN or START)");   /* r39 */
      items[0] = "Return to games";
      items[1] = "Configure joystick";
      items[2] = "Reset joystick settings";
      items[3] = "SHIFT functions";
      items[4] = "Emulator settings (vantage.cfg)";   /* 0.2 */
      items[5] = rot;
      items[6] = pp;
      items[7] = sa;
      items[8] = at;
      items[9] = sv;
      items[10] = ss;
      items[11] = hl;
      items[12] = as;
      items[13] = dl;
      items[14] = mk;
      items[15] = "Kiosk mode: off";   /* 0.2 */
      items[16] = "Exit to Linux";
      items[17] = "Reboot";
      items[18] = "Shut down";
      menu_note = ADB_CREDIT;
      sel = menu("System", items, 19, sel);
      menu_note = NULL;
      if (sel <= 0) return;
      if (sel == 1) { joystick_setup(); continue; }
      if (sel == 2) {                 /* r26: back to the default buttons */
         static const char *yn[2] = { "No, keep them", "Yes, back to the default buttons" };
         if (!exists("joystick.cfg")) { say(0, "No joystick settings saved - the default buttons are in use"); continue; }
         menu_note = "The old settings are kept as joystick.cfg.old";
         if (menu("Reset joystick settings?", yn, 2, 0) == 1) {
            if (rename("joystick.cfg", "joystick.cfg.old") == 0 || unlink("joystick.cfg") == 0) {
               jcfg_load();
               say(0, "Joystick reset: button 0 selects, 1 back, 9 start, 8 coin - START + COIN opens the System menu");
            } else
               say(1, "Couldn't remove joystick.cfg (folder not writable?)");
         }
         menu_note = NULL;
         continue;
      }
      if (sel == 3) { shift_menu(); continue; }
      if (sel == 4) { vcfg_menu(); continue; }
      if (sel == 5) { set_rotdisplay = (set_rotdisplay + 90) % 360; save_cfg(); vopt_store(vopt_find("rotdisplay"), set_rotdisplay); }
      if (sel == 6) { set_pixelperfect ^= 1; save_cfg(); vopt_store(vopt_find("pixelperfect"), set_pixelperfect); }
      if (sel == 7) { set_scanall = scan_next(set_scanall); save_cfg(); }
      if (sel == 8) { set_attractall = set_attractall < 0 ? 0 : set_attractall == 0 ? 1 : -1; save_cfg(); }
      if (sel == 9) {
         int m, nm = (int)(sizeof mins / sizeof mins[0]);
         for (m = 0; m < nm && mins[m] != set_saver; m++) ;
         set_saver = mins[(m + 1) % nm];
         save_cfg();
      }
      if (sel == 10) { set_saverstyle = (set_saverstyle + 1) % 3; save_cfg(); }
      if (sel == 11) {
         set_hidelaunch ^= 1; save_cfg();
         if (set_hidelaunch) con_hide(); else con_show();
      }
      if (sel == 12) { set_autosnaps = (set_autosnaps + 1) & 3; save_cfg(); }
      if (sel == 13) {
         if (dl_busy()) dl_stop();
         else { dl_queue_all(1); dl_poll(); }
         return;
      }
      if (sel == 14) {
         if (gen_busy() || gen_qn) { gen_qn = 0; gen_stop(); gen_total = gen_done = 0; }
         else { gen_queue_all(); gen_poll(); }
         return;
      }
      if (sel == 15) { kiosk_lock(); if (set_kiosk) return; continue; }
      if (sel == 16) { set_exit_why(0, "Exit to Linux chosen in the System menu"); running = 0; return; }
      if (sel == 17 || sel == 18) {
         gen_qn = 0; gen_stop(); dl_stop();
         save_cfg();
         video_close();
         mlog("%s chosen in the System menu", sel == 17 ? "Reboot" : "Shut down");
         if (system(sel == 17 ? "sudo -n /sbin/reboot" : "sudo -n /sbin/poweroff") != 0 &&
             system(sel == 17 ? "systemctl reboot" : "systemctl poweroff") != 0) { }
         exit(0);
      }
   }
}

/* Ask once per joystick model, including devices connected after startup. */
/* Ask once per joystick model, including devices connected after startup. */
static int offer_joystick_setup(void)
{
   static char checked[4][33];
   static const char *choices[] = { "Configure joystick", "Keep current settings" };
   int i, shown = 0;
   if (set_kiosk) return 0;
   for (i = 0; i < njoys && running; ++i) {
      char guid[33], path[64];
      int choice;
      FILE *marker;
      if (!SDL_JoystickGetAttached(joys[i])) continue;
      SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joys[i]), guid, sizeof guid);
      if (!strcmp(checked[i], guid)) continue;
      strcpy(checked[i], guid);
      snprintf(path, sizeof path, "joypad-%s.seen", guid);
      if (exists(path)) continue;
      menu_note = SDL_JoystickName(joys[i]);
      shown = 1;
      choice = menu("New joystick found", choices, 2, 0);
      menu_note = NULL;
      if (!running || choice < 0) continue;
      if (choice == 0) joystick_setup();
      marker = fopen(path, "a");
      if (marker) fclose(marker);
   }
   return shown;
}

int main(int argc, char **argv)
{
   set_autosnaps = 3;
   snprintf(set_font_bold, sizeof set_font_bold, "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
   snprintf(set_font_reg, sizeof set_font_reg, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
   {
   }
   int tab = TAB_READY, sel = 0, i, dirty = 1;
   Uint32 sel_since = 0, idle_since = SDL_GetTicks();
   int last_sel = -1, last_tab = -1;
   const char *dir = getenv("VANTAGE_DATADIR");
   if (argc > 1) dir = argv[1];
   if (dir && chdir(dir) != 0) { fprintf(stderr, "vantage-menu: cannot open %s\n", dir); return 1; }
   signal(SIGPIPE, SIG_IGN);
   mlog_open();                         /* r35 */
   {
      char cwd[300], *tty = ttyname(0);
      if (!getcwd(cwd, sizeof cwd)) snprintf(cwd, sizeof cwd, "?");
      mlog("---- pi-VAntAGE menu %s started, pid %d, folder %s, %s%s", VT_RELEASE, (int)getpid(), cwd,
           getenv("INVOCATION_ID") ? "by systemd" : tty ? "from " : "no terminal", getenv("INVOCATION_ID") ? "" : tty ? tty : "");
   }
   {  /* SIGINT/SIGTERM/SIGHUP: stop cleanly, and log which one it was */
      struct sigaction sa;
      memset(&sa, 0, sizeof sa);
      sa.sa_handler = on_quit_signal;
      sa.sa_flags = SA_RESTART;
      sigemptyset(&sa.sa_mask);
      sigaction(SIGINT, &sa, NULL); sigaction(SIGTERM, &sa, NULL); sigaction(SIGHUP, &sa, NULL);
   }
   srand((unsigned)time(NULL) ^ (unsigned)getpid());
   read_rom_dir();                      /* 0.2: before the catalogue checks for ROMs */
   load_catalogue();
   load_cfg();
   read_snap_dir();
   {  /* 0.2: pixel-perfect on in vantage.cfg is on - the System menu shows it so */
      char v[16];
      if (vcfg_get("pixelperfect", v, sizeof v) && !strcasecmp(v, "yes") && !set_pixelperfect) { set_pixelperfect = 1; save_cfg(); }
   }
   jcfg_load();
   fast_anim = getenv("VANTAGE_FE_KEYS") != NULL || getenv("VANTAGE_FE_SHOT") != NULL;
   if (!ngames) { fprintf(stderr, "vantage-menu: vantage-games.txt not found\n"); return 1; }
   atexit(exit_report);                 /* r35: runs last, after the console is back */
   atexit(con_show);                    /* r22: the console comes back however the menu ends */
   signal(SIGSEGV, con_crash); signal(SIGABRT, con_crash); signal(SIGBUS, con_crash);
   signal(SIGFPE, con_crash); signal(SIGILL, con_crash);
   if (!getenv("VANTAGE_FE_SHOT")) con_hide();
   if (!video_open()) return 1;
   {
      int k;
      mlog("joysticks: %d%s", njoys, njoys ? ":" : "");
      for (k = 0; k < njoys; k++) mlog("  %d: %s, %d buttons", k, SDL_JoystickName(joys[k]) ? SDL_JoystickName(joys[k]) : "?", SDL_JoystickNumButtons(joys[k]));
      mlog("hide launch screen %s, menu memory %ld kB", set_hidelaunch ? "on" : "off", mem_kb());
   }

   build_list(tab);
   if (!nlist) { tab = TAB_ALL; build_list(tab); }
   for (i = 0; i < nlist; i++) if (!strcmp(games[list[i]].name, set_lastgame)) sel = i;
   scroll_pos = sel;

   /* autostart once at boot (skipped with VANTAGE_NOAUTO=1) */
   if (set_autostart[0] && !getenv("VANTAGE_NOAUTO"))
      for (i = 0; i < ngames; i++)
         if (games[i].kind == 'S' && !strcmp(games[i].name, set_autostart) && games[i].have) { gen_stop(); dl_pause(); launch(&games[i]); break; }

   {
      long n = sysconf(_SC_NPROCESSORS_ONLN);
      const char *j = getenv("VANTAGE_FE_JOBS");
      gen_jobs = n >= 4 ? 3 : n >= 2 ? (int)n - 1 : 1;
      if (j && atoi(j) > 0) gen_jobs = atoi(j) > MAXJOBS ? MAXJOBS : atoi(j);
   }
   dl_notfound_load();
   if (getenv("VANTAGE_FE_MAKESNAPS")) gen_queue_all();   /* e.g. from a setup script */
   if (getenv("VANTAGE_FE_GETSNAPS") || ((set_autosnaps & 2) && !getenv("VANTAGE_FE_KEYS"))) {
      int k, need = 0;
      for (k = 0; k < ngames; k++) if (needs_snap(k) && !dl_failed[k]) need++;
      if (need) dl_queue_all(0);    /* quietly fetch what is missing */
   }
   last_tick = SDL_GetTicks();
   while (running) {
      int rows, a;
      if (offer_joystick_setup()) dirty = 1;
      if (!running) break;
      Uint32 now;
      double dt;
      if (sel >= nlist) sel = nlist ? nlist - 1 : 0;
      rows = 8;
      cur_tab = tab; cur_sel = sel;
      now = SDL_GetTicks();
      dt = (now - last_tick) / 1000.0;
      last_tick = now;
      if (dt > 0.1) dt = 0.1;
      /* ease the list and cross-fade the background */
      if (fast_anim) { scroll_pos = sel; bg_fade = 1.0; }
      else {
         double diff = sel - scroll_pos, k = dt * 14.0;
         if (k > 1) k = 1;
         if (diff > 6) scroll_pos = sel - 6; else if (diff < -6) scroll_pos = sel + 6;
         scroll_pos += (sel - scroll_pos) * k;
         if ((sel - scroll_pos) * (sel - scroll_pos) < 0.0001) scroll_pos = sel;
         if (bg_fade < 1.0) { bg_fade += dt * 3.0; if (bg_fade > 1.0) bg_fade = 1.0; }
      }
      if (badge_tick(dt)) dirty = 1;         /* r29: the logo's screenshot badge */
      if (scroll_pos != sel || bg_fade < 1.0) dirty = 1;
      if (gen_poll()) dirty = 1;
      if (dl_poll()) dirty = 1;
      {  /* redraw when a status message appears or times out */
         static int shown;
         int vis = status_visible();
         if (vis != shown) { shown = vis; dirty = 1; }
      }
      /* get a screenshot for a game that rests selected without one */
      if (sel != last_sel || tab != last_tab) { sel_since = now; last_sel = sel; last_tab = tab; }
      if (set_autosnaps && nlist && now - sel_since > 700) {
         GAME *g = &games[list[sel]];
         int idx = list[sel];
         if (g->kind == 'S') {
            int online = (set_autosnaps & 2) && !dl_failed[idx] && !dl_offline;
            if (online && needs_snap(idx)) {
               if (dl_game != idx && !dl_busy()) { dl_add(idx); dl_poll(); dirty = 1; }
            } else if (!has_snap_file(g) && (set_autosnaps & 1) && g->have && !gen_failed[idx] && !gen_busy() && !gen_qn) {
               gen_start(g); dirty = 1;
            }
         }
      }
      if (dirty) {
         begin_frame();
         draw_main(tab, sel);
         end_frame();                  /* waits for vsync: paces the animation */
         dirty = 0;
      }
      a = wait_action();
      if (a != A_NONE) { dirty = 1; idle_since = SDL_GetTicks(); }
      else if (set_saver && nlist) {   /* r14: screensaver after set_saver idle minutes */
         const char *t = getenv("VANTAGE_FE_SAVERSECS");   /* test hook: seconds instead */
         Uint32 limit = t ? (Uint32)atoi(t) * 1000u : (Uint32)set_saver * 60000u;
         if (SDL_GetTicks() - idle_since >= limit) {
            screensaver(tab, sel);
            idle_since = last_tick = SDL_GetTicks();
            dirty = 1;
            continue;
         }
      }
      switch (a) {
      case A_UP: if (sel > 0) sel--; else sel = nlist ? nlist - 1 : 0; break;
      case A_DOWN: if (sel < nlist - 1) sel++; else sel = 0; break;
      case A_LEFT: sel -= rows; if (sel < 0) sel = 0; break;
      case A_RIGHT: sel += rows; if (sel >= nlist) sel = nlist ? nlist - 1 : 0; break;
      case A_TAB: tab = (tab + 1) % NTABS; build_list(tab); sel = 0; scroll_pos = 0; break;
      case A_BACK: tab = (tab + NTABS - 1) % NTABS; build_list(tab); sel = 0; scroll_pos = 0; break;
      case A_OK:
         if (nlist && games[list[sel]].kind == 'S' && games[list[sel]].have) {
            gen_qn = 0; gen_stop(); dl_pause();
            launch(&games[list[sel]]);
            last_tick = idle_since = SDL_GetTicks();
         }
         break;
      case A_OPT:
         if (set_kiosk) { say(0, "Settings are locked (kiosk mode)"); break; }
         if (nlist && games[list[sel]].kind == 'S') {
            int gi = list[sel], k;
            options_screen(&games[gi]);
            build_list(tab);                 /* r33: a renamed game moves to its new place */
            for (k = 0; k < nlist; k++) if (list[k] == gi) { sel = k; break; }
         }
         break;
      case A_MENU:
         if (running) system_menu();
         if (list_stale) { list_stale = 0; build_list(tab); if (sel >= nlist) sel = nlist ? nlist - 1 : 0; }   /* 0.2: ROM folder changed */
         break;
      default:
         if (!dirty) SDL_Delay(15);
         break;
      }
   }
   if (quit_sig)                        /* r35 */
      set_exit_why(1, "received signal %d (%s): %s", (int)quit_sig, strsignal(quit_sig),
                   quit_sig == SIGINT ? "Ctrl+C was pressed" : quit_sig == SIGHUP ? "the terminal or SSH session it was started from closed" :
                   "something asked it to stop (systemctl stop, a shutdown, or kill)");
   gen_qn = 0; gen_stop(); dl_stop();
   save_cfg();
   video_close();
   return 0;
}
