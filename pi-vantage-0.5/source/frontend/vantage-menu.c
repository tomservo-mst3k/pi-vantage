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
#include <sys/ioctl.h>
#include <poll.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>
#include <dirent.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <dlfcn.h>
#include <zlib.h>
#include <sys/stat.h>
#include <math.h>
#include <sys/wait.h>
#include <glob.h>
#include <utime.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <errno.h>
#ifdef __GLIBC__
#include <execinfo.h>         /* r35: backtrace in the crash log */
#endif
#include "vt_png.h"         /* 0.3: Up + Coin screen captures */
#include "menu_sounds.h"      /* 0.4.6.8: the click and the pew */
#include "version.h"          /* VT_RELEASE, from ../src */
#include "sysvol.h"           /* 0.4.8: system volume 0-11, from ../src */
#include "padroles.h"         /* 0.4.2: SELECT / START / GUIDE of a pad, from ../src */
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
static int set_saverstyle = 0;  /* 0 slideshow of screenshots, 1 dim the menu, 2 blank, 3 display off (sleep, 0.4.6.2) */
static int set_assistscale;      /* r24: fe.cfg's turn assist values are 0-50, not frames */
static int set_sysvol = SYSVOL_DEFAULT;   /* 0.4.8: overall volume 0-11 (menu sounds and every game) */
static int set_menusound = 1;   /* 0.4.6.8: a soft click in the list and a faint pew when a game starts */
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

/* 0.4.6.6: every log lives in the logs/ folder (also reachable from the remote access page); logs left in
   the old places by an earlier version are moved there once */
static void logs_init(void)
{
   static const char *old[][2] = { { "vantage-menu.log", "logs/vantage-menu.log" }, { "vantage-menu.log.old", "logs/vantage-menu.log.old" },
                                   { "vantage-last.log", "logs/vantage-last.log" }, { "vantage.log", "logs/vantage.log" },
                                   { "build.log", "logs/build.log" }, { "snaps/download.log", "logs/download.log" },
                                   { "snaps/download.old.log", "logs/download.old.log" } };
   unsigned i;
   struct stat st;
   mkdir("logs", 0755);
   for (i = 0; i < sizeof old / sizeof old[0]; i++)
      if (stat(old[i][0], &st) == 0 && stat(old[i][1], &st) != 0) rename(old[i][0], old[i][1]);
}

static void mlog_open(void)
{
   struct stat st;
   logs_init();
   if (stat("logs/vantage-menu.log", &st) == 0 && st.st_size > 1024 * 1024) rename("logs/vantage-menu.log", "logs/vantage-menu.log.old");
   mlog_f = fopen("logs/vantage-menu.log", "a");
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
      if (sscanf(line, "menusound=%d", &set_menusound) == 1) continue;
      if (sscanf(line, "sysvol=%d", &set_sysvol) == 1) { if (set_sysvol < 0 || set_sysvol > SYSVOL_MAX) set_sysvol = SYSVOL_DEFAULT; continue; }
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
   fprintf(f, "sysvol=%d\n", set_sysvol);
   fprintf(f, "scanlines=%d\nsaver=%d\nsaverstyle=%d\nhidelaunch=%d\nmenusound=%d\nassistscale=1\nattractsound=%d\nkiosk=%d\n", set_scanall, set_saver, set_saverstyle, set_hidelaunch, set_menusound, set_attractall, set_kiosk);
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

/* 0.4.2: without joystick.cfg, SELECT, START and GUIDE are the buttons SDL's pad database names for the pad
   that was last used (the old fixed 8, 9 and 10 for a pad it doesn't know), see padroles.h */
static PadRoles defroles = { 8, 9, 10 };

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

/* 0.4.2: pads are told apart by their GUID.  joypads/<guid>.seen says the Gamepad found offer was dealt with for that
   pad, joypads/<guid>.cfg keeps its button setup; joystick.cfg (what the emulator reads) is the copy for the pad in use. */
static char active_guid[40];     /* the pad whose setup joystick.cfg holds */
static int joy_pending, joy_target;   /* a pad was plugged in: look at pad number joy_target at the next menu turn */
static void pad_guid(SDL_Joystick *j, char *out, size_t n) { SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(j), out, (int)n); }
static void pad_path(const char *guid, const char *ext, char *out, size_t n) { snprintf(out, n, "joypads/%.36s.%s", guid, ext); }
static int pad_known(const char *guid) { char p[100]; pad_path(guid, "seen", p, sizeof p); return exists(p); }
static void pad_mark_seen(const char *guid)
{
   char p[100];
   FILE *f;
   mkdir("joypads", 0755);
   pad_path(guid, "seen", p, sizeof p);
   if ((f = fopen(p, "w")) != NULL) { fputs("pi-VAntAGE has offered default or custom buttons for this pad.\n", f); fclose(f); }
}
static int copy_file(const char *from, const char *to)
{
   FILE *a = fopen(from, "rb"), *b;
   char tmp[160], buf[1024];
   size_t n;
   int ok = 1;
   if (!a) return 0;
   snprintf(tmp, sizeof tmp, "%s.tmp", to);
   if (!(b = fopen(tmp, "wb"))) { fclose(a); return 0; }
   while ((n = fread(buf, 1, sizeof buf, a)) > 0) if (fwrite(buf, 1, n, b) != n) ok = 0;
   fclose(a);
   if (fclose(b) != 0) ok = 0;
   if (!ok || rename(tmp, to) != 0) { unlink(tmp); return 0; }
   return 1;
}
static void pad_store(const char *guid)      /* joystick.cfg was saved: keep it for this pad */
{
   char p[100];
   if (!guid[0]) return;
   pad_mark_seen(guid);
   pad_path(guid, "cfg", p, sizeof p);
   copy_file("joystick.cfg", p);
}
static void pad_apply(const char *guid)      /* make joystick.cfg this pad's setup (none = the default buttons) */
{
   char p[100];
   pad_path(guid, "cfg", p, sizeof p);
   if (!(exists(p) && copy_file(p, "joystick.cfg"))) unlink("joystick.cfg");
   snprintf(active_guid, sizeof active_guid, "%s", guid);
   jcfg_load();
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
   if (rename("joystick.cfg.tmp", "joystick.cfg") != 0) return 0;
   pad_store(active_guid);
   return 1;
}

/* r25: with SHIFT held, a pad button as a menu action: -1 when it has no
   shifted function (then it does its usual one) */
/* r27: the SHIFT button; without joystick.cfg, the old layout's START (9) */
static int hot_btn(void) { return jcfg ? jbtn[J_HOT] : defroles.start; }

static int jshift_action(int b)
{
   int k;
   if (!jcfg) return b == defroles.back ? A_MENU : -1;   /* r27: no setup yet: START + SELECT = System menu */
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
   if (!jcfg) {                     /* 0.4.2: no setup yet. 0 selects, 1 is options, SELECT is back, START the next tab,
                                       GUIDE the System menu; every other button does nothing (it used to select) */
      if (b == defroles.back) return A_BACK;
      if (b == defroles.start) return A_TAB;
      if (b == defroles.guide) return A_MENU;
      if (b == 0) return A_OK;
      if (b == 1) return A_OPT;
      return A_NONE;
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

/* 0.4.2: the pad that just sent a button event supplies the default SELECT / START / GUIDE */
static void pad_roles_of(SDL_JoystickID id)
{
   int i;
   for (i = 0; i < njoys; i++) if (SDL_JoystickInstanceID(joys[i]) == id) padroles(joys[i], &defroles);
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
static int chord_test;          /* test hook: 'C' in the key script */
static int web_hot;             /* 0.4.2: Shift+W - the hidden GPIO setup page on the network (read by the GPIO screen) */
static Uint32 coin_wait;        /* when a lone Coin was pressed, 0 = none */
static int coin_button(int b) { return jcfg ? b == jbtn[J_COIN] : b == defroles.back; }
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

/* 0.4.6.9: a key still held down when the screen opens (the Enter that started the menu from the command line,
   the Esc that left a game) makes the system send "key repeat" events; the menu never saw the key go down, so it
   took the first one for a fresh press: Enter started the selected game, Esc opened the System menu.  For one
   second after the screen opens, keyboard presses are ignored (and logged); the pad is not affected. */
static int kbd_guard_pending;
static Uint32 kbd_guard_until;
static int kbd_guard_logged;

/* 0.4.6.11: the same for the pad (a button down event in the first 0.8 s after the screen opens is ignored), and a trace:
   for 5 s after the screen opens every key / pad button event is written to the menu log, and whatever opens the
   System menu is named there, so a surprise jump to it can be traced to the button that caused it. */
static Uint32 pad_guard_until, trace_until, screen_open_tick;
static char last_in[140] = "(nothing yet)";
static void in_note(const char *fmt, ...)
{
   va_list ap;
   va_start(ap, fmt);
   vsnprintf(last_in, sizeof last_in, fmt, ap);
   va_end(ap);
   if (SDL_GetTicks() < trace_until) mlog("input: %s", last_in);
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
         if (c == 'C') { chord_test = 1; return A_OK; }      /* B1 with Up held */
         if (c == 'W') { web_hot = 1; return A_REDRAW; }    /* Shift+W */
         m = strchr(map, c);
         return m ? (int)(m - map) : A_NONE;
      }
   }
   {  /* test hook: VANTAGE_FE_JOYEV="d9,d0,u0,u9" - pad button down/up events, 200 ms apart */
      static const char *je; static int init; static Uint32 next;
      if (!init) { je = getenv("VANTAGE_FE_JOYEV"); init = 1; next = SDL_GetTicks() + (getenv("VANTAGE_FE_JOYEV_AT") ? atoi(getenv("VANTAGE_FE_JOYEV_AT")) : 1500); }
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
   if (kbd_guard_pending) {
      Uint32 now_ = SDL_GetTicks();
      kbd_guard_pending = 0; kbd_guard_until = now_ + 1000; kbd_guard_logged = 0;
      pad_guard_until = now_ + 800; trace_until = now_ + 5000; screen_open_tick = now_;
   }
   {  /* test hook: VANTAGE_FE_KEYEV="300,2500" - Return key presses at these milliseconds after the first poll */
      static const char *ke; static int init; static Uint32 t0;
      if (!init) { ke = getenv("VANTAGE_FE_KEYEV"); init = 1; t0 = SDL_GetTicks(); }
      if (ke && *ke && SDL_GetTicks() - t0 >= (Uint32)atoi(ke)) {
         SDL_Event u; memset(&u, 0, sizeof u);
         u.type = SDL_KEYDOWN; u.key.state = SDL_PRESSED; u.key.keysym.sym = SDLK_RETURN; u.key.keysym.scancode = SDL_SCANCODE_RETURN;
         u.key.timestamp = SDL_GetTicks();
         SDL_PushEvent(&u);
         while (*ke && *ke != ',') ke++;
         if (*ke == ',') ke++;
      }
   }
   for (;;) {
      if (cap_undo > 0) { cap_undo--; return A_DOWN; }   /* 0.3: back to where Up was pressed */
      if (cap_pending) { capture_now(); return A_REDRAW; }   /* the screen as drawn, then show the note */
      while (SDL_PollEvent(&e)) {
         switch (e.type) {
         case SDL_QUIT: set_exit_why(1, "SDL asked the menu to quit (SDL_QUIT event)"); running = 0; return A_MENU;
         case SDL_KEYDOWN:
            if (!e.key.repeat) in_note("key %s DOWN, %ld ms after the screen opened", SDL_GetKeyName(e.key.keysym.sym), (long)(SDL_GetTicks() - screen_open_tick));
            if (SDL_GetTicks() < kbd_guard_until) {   /* 0.4.6.9: see kbd_guard_pending */
               if (!kbd_guard_logged++) mlog("key %s ignored: it arrived within a second of the screen opening (still held from before?)", SDL_GetKeyName(e.key.keysym.sym));
               break;
            }
            if (text_mode) {               /* r33: typing a game's name */
               SDL_Keycode k = e.key.keysym.sym;
               char c;
               if (k == SDLK_BACKSPACE) { held = A_NONE; return A_DEL; }
               if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return A_SAVE;
               if (k == SDLK_ESCAPE) return A_MENU;
               if (k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT &&
                   (c = key_char(k, e.key.keysym.mod)) != 0) { held = A_NONE; text_char = c; return A_CHAR; }
            }
            if (e.key.keysym.sym == SDLK_w && (e.key.keysym.mod & KMOD_SHIFT) && !e.key.repeat) { web_hot = 1; return A_REDRAW; }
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
            pad_roles_of(e.jbutton.which);
            in_note("pad button %d DOWN, %ld ms after the screen opened", e.jbutton.button, (long)(SDL_GetTicks() - screen_open_tick));
            if (SDL_GetTicks() < pad_guard_until) {            /* 0.4.6.11: see pad_guard_until */
               mlog("pad button %d ignored: it came within a second of the screen opening (still held from the game?)", e.jbutton.button);
               break;
            }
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
               if (coin_wait) {            /* 0.4.2: COIN / SELECT went down first: the pair still counts, in either order */
                  int sa = jshift_action(jcfg ? jbtn[J_COIN] : defroles.back);
                  if (sa >= 0) { coin_wait = 0; hk_used = 1; if (sa != A_NONE) return sa; }
               }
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
            pad_roles_of(e.jbutton.which);
            in_note("pad button %d UP, %ld ms after the screen opened", e.jbutton.button, (long)(SDL_GetTicks() - screen_open_tick));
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
            if (j && !dup && njoys < 4) { joys[njoys] = j; joylive[njoys] = 0; joyopened[njoys] = SDL_GetTicks(); padroles(j, &defroles); joy_target = njoys; joy_pending = 1; njoys++; }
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
               int a = jbutton_action(jcfg ? jbtn[J_COIN] : defroles.back);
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
        logs/download.log so problems can be traced. ---- */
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
   FILE *f = fopen("logs/download.log", "a");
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
      if (stat("logs/download.log", &st) == 0 && st.st_size > 200000) rename("logs/download.log", "logs/download.old.log");
   }
   dl_log("%s %s ", games[dl_game].name, dl_srcname);
   pid = fork();
   if (pid == 0) {
      FILE *n = freopen("logs/download.log", "a", stdout);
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
         say(1, "No connection for screenshot downloads (curl error %d) - see logs/download.log", ec);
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

/* ---- 0.4.6.8: menu sounds.  The audio device is opened with the screen and closed with it (video_close), so it is never
        held while a game runs.  Everything is silent, and logged once, if no device can be opened. ---- */
static SDL_AudioDeviceID aud_dev;
static short *snd_click_buf, *snd_pew_buf;
static int snd_click_n, snd_pew_n, aud_failed;
static Uint32 snd_last;

static void audio_open(void)
{
   SDL_AudioSpec want, have;
   if (!set_menusound || aud_dev || getenv("VANTAGE_FE_SHOT")) return;
   if (!snd_click_buf) snd_click_buf = ms_click(&snd_click_n);
   if (!snd_pew_buf) snd_pew_buf = ms_pew(&snd_pew_n);
   if (!snd_click_buf || !snd_pew_buf) return;
   if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { if (!aud_failed++) mlog("menu sounds: no audio (%s)", SDL_GetError()); return; }
   SDL_zero(want);
   want.freq = MS_RATE; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512;
   aud_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
   if (!aud_dev) {
      if (!aud_failed++) mlog("menu sounds: cannot open the audio device (%s)", SDL_GetError());
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      return;
   }
   SDL_PauseAudioDevice(aud_dev, 0);
}

static void audio_close(void)
{
   if (aud_dev) { SDL_CloseAudioDevice(aud_dev); aud_dev = 0; }
   if (SDL_WasInit(SDL_INIT_AUDIO)) SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

static void snd_play(const short *b, int n)
{
   static short tmp[48000];                         /* 0.4.8: scaled by the system volume (a copy, the originals stay as made) */
   float g = sysvol_gain(set_sysvol);
   int i;
   if (n > (int)(sizeof tmp / sizeof tmp[0])) n = (int)(sizeof tmp / sizeof tmp[0]);
   for (i = 0; i < n; i++) { float v = b[i] * g; tmp[i] = (short)(v > 32767.f ? 32767 : v < -32768.f ? -32768 : v); }
   SDL_ClearQueuedAudio(aud_dev);
   if (g > 0.0f) SDL_QueueAudio(aud_dev, tmp, (Uint32)n * sizeof *tmp);
}

static void snd_click(void)
{
   Uint32 now = SDL_GetTicks();
   if (!aud_dev || !set_menusound || now - snd_last < 35) return;     /* a fast scroll gives a soft patter, not a buzz */
   snd_last = now;
   snd_play(snd_click_buf, snd_click_n);
}

/* the pew, then a wait for it to finish before the screen (and so the audio device) is handed to the game */
static void snd_pew(void)
{
   int waited = 0;
   if (!aud_dev || !set_menusound) return;
   snd_play(snd_pew_buf, snd_pew_n);
   while (SDL_GetQueuedAudioSize(aud_dev) > 0 && waited < 400) { SDL_Delay(5); waited += 5; }
   SDL_Delay(40);                                                      /* what the hardware still holds */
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
   { const char *fs = getenv("VANTAGE_FE_SIZE"); int fw = 1280, fh = 720;   /* test hook: WxH window */
     if (fs && sscanf(fs, "%dx%d", &fw, &fh) != 2) { fw = 1280; fh = 720; }
   win = SDL_CreateWindow("pi-VAntAGE " VT_RELEASE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, fw, fh,
                          getenv("VANTAGE_FE_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); }
   if (!win) { snprintf(err, n, "SDL_CreateWindow: %s", SDL_GetError()); SDL_Quit(); return 0; }
   ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
   if (!ren) {
      mlog("GPU renderer failed (%s), trying others", SDL_GetError());
      SDL_SetHint(SDL_HINT_RENDER_DRIVER, ""); ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
   }
   if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_TARGETTEXTURE);
   if (!ren) { snprintf(err, n, "SDL_CreateRenderer: %s", SDL_GetError()); SDL_DestroyWindow(win); win = NULL; SDL_Quit(); return 0; }
   kbd_guard_pending = 1;
   audio_open();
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
   audio_close();                      /* 0.4.6.8: the audio device is free for the game */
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
   echoed, and the emulator's messages go to logs/vantage-last.log instead, so the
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

/* 0.4.6.5: black the console again (anything printed to it since it was hidden is wiped) */
static void con_rehide(void)
{
   if (con_hidden && con_fd >= 0) con_write("\033[0m\033[30;40m\033[?25l\033[2J\033[3J\033[H");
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
      static const char m[] = "vantage-menu: crashed - details in logs/vantage-menu.log\n";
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
      fprintf(stderr, "vantage-menu: stopped - %s\n(details in %s/logs/vantage-menu.log)\n", exit_why, cwd);
   }
   if (mlog_f) { fclose(mlog_f); mlog_f = NULL; }
}

/* 0.4.6.7: diagnostics saved in logs/ by themselves, so nobody has to run systemctl or journalctl by hand.
     system-info.txt  the Pi, OS, kernel, boot line, config.txt, the service file, throttling, Wi-Fi, USB and pads (at each menu start;
                      the previous one is kept as system-info.txt.old)
     journal.txt      the last 300 journal lines of the vantage-menu service (menu start, and after every game)
     kernel.txt       the last 150 kernel messages (USB, pad, Wi-Fi and under-voltage events show here)
     journal-prevboot.txt   the same journal from the boot before this one (menu start)
   The commands run in a background shell at low priority, so the menu isn't held up; each file is written whole or not at all.
   Nothing secret goes in: no Wi-Fi name or password, no remote access PIN. */
#define DIAG_JOURNAL \
   "if command -v journalctl >/dev/null 2>&1; then\n" \
   " { echo \"# journalctl -u vantage-menu -b (last 300 lines), written $(date '+%F %T')\"; nice -n 19 timeout 15 journalctl -u vantage-menu -b --no-pager -n 300 2>&1; } > logs/journal.txt.tmp; mv logs/journal.txt.tmp logs/journal.txt\n" \
   " { echo \"# journalctl -k -b (last 150 kernel lines), written $(date '+%F %T')\"; nice -n 19 timeout 15 journalctl -k -b --no-pager -n 150 2>&1; } > logs/kernel.txt.tmp; mv logs/kernel.txt.tmp logs/kernel.txt\n" \
   "else echo 'journalctl is not installed' > logs/journal.txt; fi\n"

#define DIAG_INFO \
   "[ -f logs/system-info.txt ] && mv logs/system-info.txt logs/system-info.txt.old\n" \
   "{\n" \
   "echo \"pi-VAntAGE $VT_REL, written $(date '+%F %T')\"\n" \
   "echo; echo '## Pi model'; cat /proc/device-tree/model 2>/dev/null | tr -d '\\000'; echo\n" \
   "echo; echo '## OS'; grep -E '^(PRETTY_NAME|VERSION)=' /etc/os-release 2>/dev/null\n" \
   "echo; echo '## Kernel'; uname -a\n" \
   "echo; echo '## Boot line (cmdline.txt)'; cat /proc/cmdline\n" \
   "echo; echo '## Uptime, load, memory'; uptime; grep -E 'MemTotal|MemAvailable|SwapTotal' /proc/meminfo\n" \
   "echo; echo '## Disk'; df -h / /opt/vantage 2>&1\n" \
   "echo; echo '## Temperature and power'\n" \
   "[ -r /sys/class/thermal/thermal_zone0/temp ] && echo \"CPU temp: $(( $(cat /sys/class/thermal/thermal_zone0/temp) / 1000 )) C\"\n" \
   "if command -v vcgencmd >/dev/null 2>&1; then vcgencmd get_throttled; vcgencmd measure_clock arm; vcgencmd get_mem arm; vcgencmd get_mem gpu; fi\n" \
   "echo; echo '## config.txt (without comments)'\n" \
   "for f in /boot/firmware/config.txt /boot/config.txt; do [ -r $f ] && { echo \"[$f]\"; grep -v -E '^[[:space:]]*(#|$)' $f; break; }; done\n" \
   "echo; echo '## systemctl cat vantage-menu'; systemctl cat vantage-menu 2>&1\n" \
   "echo; echo '## getty@tty1'; echo \"enabled: $(systemctl is-enabled getty@tty1 2>&1)  active: $(systemctl is-active getty@tty1 2>&1)\"\n" \
   "echo; echo '## Service state'; systemctl is-active vantage-menu 2>&1; systemctl show vantage-menu -p NRestarts,ActiveEnterTimestamp 2>&1\n" \
   "echo; echo '## Wi-Fi (rfkill and links, no network name)'\n" \
   "for d in /sys/class/rfkill/rfkill*; do [ -r $d/type ] && echo \"$(cat $d/type): soft=$(cat $d/soft) hard=$(cat $d/hard)\"; done\n" \
   "for d in /sys/class/net/*; do echo \"$(basename $d): $(cat $d/operstate 2>/dev/null)\"; done\n" \
   "echo; echo '## USB'; lsusb 2>/dev/null\n" \
   "echo; echo '## Input devices'; grep -E '^(N: Name|H: Handlers)' /proc/bus/input/devices 2>/dev/null\n" \
   "echo; echo '## Display'; for d in /sys/class/drm/card*-*; do [ -r $d/status ] && echo \"$(basename $d): $(cat $d/status) $(head -1 $d/modes 2>/dev/null)\"; done\n" \
   "echo; echo '## Running as'; id\n" \
   "echo; echo '## vantage.cfg'; cat vantage.cfg 2>/dev/null\n" \
   "echo; echo '## menu settings'; cat \"$VT_FECFG\" 2>/dev/null\n" \
   "echo; echo '## logs folder'; ls -l logs 2>&1\n" \
   "} > logs/system-info.txt.tmp 2>&1; mv logs/system-info.txt.tmp logs/system-info.txt\n" \
   "if command -v journalctl >/dev/null 2>&1; then\n" \
   " { echo \"# journalctl -u vantage-menu, previous boot (last 150 lines), written $(date '+%F %T')\"; nice -n 19 timeout 15 journalctl -u vantage-menu -b -1 --no-pager -n 150 2>&1; } > logs/journal-prevboot.txt.tmp; mv logs/journal-prevboot.txt.tmp logs/journal-prevboot.txt\n" \
   "fi\n"

static void diag_run(const char *what)
{
   FILE *p;
   signal(SIGPIPE, SIG_IGN);
   p = popen("sh -s", "w");
   if (!p) { mlog("diagnostics: cannot start a shell (%s)", strerror(errno)); return; }
   fputs("{\n", p);
   fputs(what, p);
   fputs("} >/dev/null 2>&1 &\n", p);     /* background: the shell returns at once */
   pclose(p);
}

static void diag_start(void)
{
   setenv("VT_REL", VT_RELEASE, 1);
   setenv("VT_FECFG", fe_cfg, 1);
   diag_run(DIAG_INFO DIAG_JOURNAL);
}

static void diag_after_game(void)
{
   diag_run(DIAG_JOURNAL);
}

/* the CPU temperature and the Pi's throttling flags (under-voltage and so on), for the menu log */
static void health_text(char *out, size_t n)
{
   long mt = -1;
   unsigned long th = 0;
   int have = 0;
   FILE *f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
   if (f) { if (fscanf(f, "%ld", &mt) != 1) mt = -1; fclose(f); }
   f = fopen("/sys/devices/platform/soc/soc:firmware/get_throttled", "r");
   if (f) { if (fscanf(f, "%lx", &th) == 1) have = 1; fclose(f); }
   if (!have) {
      f = popen("vcgencmd get_throttled 2>/dev/null", "r");
      if (f) { char b[80] = ""; if (fgets(b, sizeof b, f) && strstr(b, "0x")) { th = strtoul(strstr(b, "0x"), NULL, 16); have = 1; } pclose(f); }
   }
   snprintf(out, n, "CPU %.1f C", mt >= 0 ? mt / 1000.0 : -1.0);
   if (mt < 0) snprintf(out, n, "CPU temp unknown");
   if (have) {
      size_t l = strlen(out);
      snprintf(out + l, n - l, ", throttle flags 0x%lx%s%s%s%s%s%s", th,
               th & 0x1 ? " UNDER-VOLTAGE NOW" : "", th & 0x2 ? " arm freq capped" : "", th & 0x4 ? " THROTTLED" : "",
               th & 0x8 ? " soft temp limit" : "", th & 0x10000 ? " (under-voltage has occurred since boot)" : "",
               th & 0x40000 ? " (throttling has occurred since boot)" : "");
   } else {
      size_t l = strlen(out);
      snprintf(out + l, n - l, ", throttle flags unavailable");
   }
}

/* in the child: send the emulator's messages to vantage-last.log when they
   would otherwise land on the screen (not when they go to the journal) */
static void quiet_child(void)
{
   int fd;
   /* 0.4.6.7: the game's messages always go to logs/vantage-last.log (the one before is kept as .old), so they are
      on hand whether the menu runs from a shell or as the autostart service; the exception is Hide launch screen
      off from a terminal, where they stay on the screen */
   if (!set_hidelaunch && (isatty(1) || isatty(2))) return;
   rename("logs/vantage-last.log", "logs/vantage-last.log.old");
   fd = open("logs/vantage-last.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
   if (fd < 0) fd = open("/dev/null", O_WRONLY);
   if (fd < 0) return;
   dup2(fd, 1);
   dup2(fd, 2);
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
      FILE *f = fopen("logs/vantage-last.log", "r");
      if (f && set_hidelaunch && (isatty(1) || isatty(2))) {
         while (fgets(line, sizeof line, f)) {
            line[strcspn(line, "\r\n")] = 0;
            if (line[0]) snprintf(why, sizeof why, "%s", line);
         }
      }
      if (f) fclose(f);
   }
   if (code == 127)
      say(1, "The game couldn't start: the emulator didn't load%s%s", why[0] ? " - " : " (see logs/vantage-last.log or journalctl -u vantage-menu)", why);
   else if (why[0])
      say(1, "The game ended with an error (code %d): %s", code, why);
   else
      say(1, "The game ended with an error (code %d) - details in logs/vantage-last.log or journalctl -u vantage-menu", code);
}

static time_t game_t0;

/* ---- 0.4.2: GPIO keymap profiles.  A profile is a file in gpio-profiles/ holding the pins, the shift switch and the shifted keys
        (the same lines as in gpio.cfg).  gpio-games.cfg says which game uses which profile ("pacman=Fighters").  When such a
        game is launched, the menu writes the profile's name into gpio-override; vantage-gpio notices, uses that profile, and
        goes back to gpio.cfg when the file is removed after the game. ---- */
static int gpio_enabled(void);
static void gpio_load_file(const char *path, int *pin);
static void gpio_write_mapping(FILE *o, const int *pin);
static int prof_name_ok(const char *n)
{
   const char *p;
   if (!*n || strlen(n) > 24) return 0;
   for (p = n; *p; p++) if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-' || *p == ' ')) return 0;
   return 1;
}
static int gg_get(const char *rom, char *prof, size_t n)       /* the profile set for a game, or "" */
{
   FILE *f = fopen("gpio-games.cfg", "r");
   char line[120];
   prof[0] = 0;
   if (!f) return 0;
   while (fgets(line, sizeof line, f)) {
      char *eq = strchr(line, '=');
      if (!eq) continue;
      line[strcspn(line, "\r\n")] = 0;
      *eq = 0;
      if (!strcmp(line, rom) && prof_name_ok(eq + 1)) { snprintf(prof, n, "%s", eq + 1); break; }
   }
   fclose(f);
   return prof[0] != 0;
}
static int gg_set(const char *rom, const char *prof)          /* prof "" or NULL: back to the default keymap */
{
   FILE *f = fopen("gpio-games.cfg", "r"), *o;
   char line[120], keep[120][64];
   int nk = 0, i;
   if (f) {
      while (fgets(line, sizeof line, f) && nk < 120) {
         char *eq = strchr(line, '=');
         if (!eq || line[0] == '#') continue;
         line[strcspn(line, "\r\n")] = 0;
         if (!strncmp(line, rom, (size_t)(eq - line)) && (size_t)(eq - line) == strlen(rom)) continue;
         snprintf(keep[nk++], 64, "%s", line);
      }
      fclose(f);
   }
   if (!(o = fopen("gpio-games.cfg.tmp", "w"))) return 0;
   fputs("# which GPIO keymap profile (gpio-profiles/NAME.cfg) each game uses: rom=Name\n", o);
   for (i = 0; i < nk; i++) fprintf(o, "%s\n", keep[i]);
   if (prof && *prof) fprintf(o, "%s=%s\n", rom, prof);
   if (fclose(o) != 0) return 0;
   return rename("gpio-games.cfg.tmp", "gpio-games.cfg") == 0;
}
static void gpio_clear_override(void) { unlink("gpio-override"); }
static void gpio_apply_game_profile(const char *rom)
{
   char prof[64], path[120];
   FILE *f;
   gpio_clear_override();
   if (!gg_get(rom, prof, sizeof prof) || !gpio_enabled()) return;
   snprintf(path, sizeof path, "gpio-profiles/%s.cfg", prof);
   if (access(path, R_OK) != 0) { mlog("GPIO profile %s for %s is missing: using the default keymap", prof, rom); return; }
   if ((f = fopen("gpio-override", "w")) != NULL) { fprintf(f, "%s\n", prof); fclose(f); mlog("GPIO profile for %s: %s", rom, prof); SDL_Delay(500); }
}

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
   gpio_apply_game_profile(g->name);    /* 0.4.2: this game's GPIO keymap, if it has one */
   {  char hb[200]; health_text(hb, sizeof hb); mlog("health before %s: %s", g->name, hb); }
   con_hide();                          /* r22: keep the console blank meanwhile */
   con_rehide();                        /* 0.4.6.5: and blank again, in case anything was printed since */
   snd_pew();                           /* 0.4.6.8: a faint pew, then the game */
   video_close();                       /* hand the screen to the emulator */
   game_t0 = time(NULL);
   pid = fork();
   if (pid == 0) {
      quiet_child();
      setenv("VANTAGE_SWAP12", o && o->swap12 ? "1" : "0", 1);
      { char sb[8]; snprintf(sb, sizeof sb, "%d", set_sysvol); setenv("VANTAGE_SYSVOL", sb, 1); }   /* 0.4.8 */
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
   gpio_clear_override();               /* 0.4.2: back to the default GPIO keymap */
   if (quit_sig) mlog("signal %d (%s) arrived during the game", (int)quit_sig, strsignal(quit_sig));
   if (con_hidden && con_saved_ok) tcflush(con_fd, TCIFLUSH);   /* drop keys typed during the game */
   {  char hb[200]; health_text(hb, sizeof hb); mlog("health after %s: %s", g->name, hb); }
   con_rehide();                        /* 0.4.6.5: nothing left over from the game shows between it and the menu */
   if (!video_open()) {
      char why[sizeof exit_why];
      snprintf(why, sizeof why, "%s", exit_why);
      exit_why[0] = 0;
      set_exit_why(1, "couldn't get the screen back after %s - %s", g->name, why);
      exit(1);
   }
   diag_after_game();                   /* 0.4.6.7: journal.txt and kernel.txt, refreshed after every game */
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

/* 0.4.6.4: a small Wi-Fi symbol beside the build line.  0 no Wi-Fi on this Pi (nothing drawn), 1 turned off,
   2 on but not connected, 3 connected.  Read from /sys every few seconds. */
static int wifi_state(void);
static int wifi_icon_state(void)
{
   static int st = -1;
   static Uint32 at;
   Uint32 now = SDL_GetTicks();
   if (st >= 0 && now - at < 3000) return st;
   at = now;
   {
      const char *ov = getenv("VANTAGE_FE_WIFI");     /* test runs */
      if (ov) return st = atoi(ov) & 3;
   }
   {
      int w = wifi_state();
      if (w < 0) st = 0;
      else if (!w) st = 1;
      else {
         glob_t g;
         size_t i;
         st = 2;
         if (glob("/sys/class/net/wl*/operstate", 0, NULL, &g) == 0) {
            for (i = 0; i < g.gl_pathc; i++) {
               char l[32] = "";
               FILE *f = fopen(g.gl_pathv[i], "r");
               if (!f) continue;
               if (fgets(l, sizeof l, f) && !strncmp(l, "up", 2)) st = 3;
               fclose(f);
            }
            globfree(&g);
         }
      }
   }
   return st;
}

static void draw_wifi(int x, int top, int s, int st)
{
   int px = x + s / 2, py = top + s * 9 / 10, a, r, t = s / 9 < 2 ? 2 : s / 9;
   Uint32 col = st == 3 ? 0x5ddc7a : st == 2 ? 0xe0a030 : 0x6a7390;
   int al = st == 3 ? 255 : st == 2 ? 190 : 150;
   for (r = 1; r <= 3; r++) {
      int rad = s * r * 28 / 100;
      for (a = -45; a <= 45; a += 3) {
         double th = a * 3.14159265 / 180.0;
         fill(px + (int)(rad * sin(th)) - t / 2, py - (int)(rad * cos(th)) - t / 2, t, t, col, al);
      }
   }
   fill(px - t, py - t, t * 2, t * 2, col, al);
   if (st == 1) {                                  /* off: a slash across */
      int k;
      for (k = 0; k <= s; k++) fill(x + k - t / 2, top + s - k - t / 2, t, t, 0xe05555, 230);
   }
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
         int ws = wifi_icon_state(), iw = text_h(F_TINY) * 3 / 4, bw = text_w(F_TINY, bi);
         if (portrait()) text_draw(F_TINY, bi, W / 2, by, 0x7f8aac, 200, 1, 0);
         else text_draw(F_TINY, bi, W - W / 25, by, 0x7f8aac, 200, 2, 0);
         if (ws) draw_wifi((portrait() ? W / 2 - bw / 2 : W - W / 25 - bw) - iw - text_h(F_TINY) / 3, by + (text_h(F_TINY) - iw) / 2, iw, ws);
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
static int menu_note_red;       /* 0.4.2: that small print in red */
static const char *const *menu_notes;  /* 0.2: small print for each item instead */
static int menu_lr;             /* 0.2: Left/Right return the item too, with menu_dir -1 / +1 */
static int menu_chord;          /* 0.4.2: set by the System menu: hold Up and press B1 returns -2 (manage the hidden items) */
static const char *menu_hint;   /* 0.4.2: replaces the footer's key hint */
static int menu_up_held(void)
{
   const Uint8 *k = SDL_GetKeyboardState(NULL);
   if (chord_test) { chord_test = 0; return 1; }
   return k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_R] || joy_direction() == A_UP;
}
static int menu_dir;            /* 0.2: how the last item was chosen: 0 = B1, -1 Left, +1 Right */

static int menu(const char *title, const char **items, int nitems, int sel)
{
   int dirty = 1, menu_top = 0;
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
            { int tw = text_w(F_BIG, title); if (tw > need) need = tw; }   /* 0.4.2: room for a long title too */
            if (menu_note) { int tw = text_w(F_TINY, menu_note); if (tw > need) need = tw; }
            need = need * 10 / 9 + W / 25 + W / 20;
            if (need > pw) pw = need < W * 94 / 100 ? need : W * 94 / 100;
         }
         int nvis = nitems;              /* 0.4.2: a menu that still can't fit scrolls with Up / Down */
         if (rowh * nitems + chrome > H * 95 / 100) { nvis = (H * 95 / 100 - chrome) / rowh; if (nvis < 3) nvis = 3; if (nvis > nitems) nvis = nitems; }
         if (sel < menu_top) menu_top = sel;
         if (sel >= menu_top + nvis) menu_top = sel - nvis + 1;
         if (menu_top > nitems - nvis) menu_top = nitems - nvis;
         if (menu_top < 0) menu_top = 0;
         int ph = rowh * nvis + chrome, px = (W - pw) / 2, py = (H - ph) / 2;
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 150);
         panel(px, py, pw, ph, 0x0c1226, 235);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, title, W / 2, py + text_h(F_BIG) / 3, 0xf6c445, 255, 1, 1);
         for (i = menu_top; i < menu_top + nvis; i++) {
            int y = py + text_h(F_BIG) * 3 / 2 + (i - menu_top) * rowh;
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
         if (menu_top > 0) text_draw(F_SMALL, "^", px + pw - pw / 40, py + text_h(F_BIG) * 3 / 2, 0xf6c445, 255, 2, 0);
         if (menu_top + nvis < nitems) text_draw(F_SMALL, "v", px + pw - pw / 40, py + text_h(F_BIG) * 3 / 2 + nvis * rowh - text_h(F_SMALL), 0xf6c445, 255, 2, 0);
         {
            const char *note = menu_notes ? menu_notes[sel] : menu_note;
            if (note && *note) {
               char fit[300];
               text_fit(F_TINY, note, pw * 19 / 20, fit, sizeof fit);
               text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 7 / 2, menu_notes ? 0x9aa6c8 : menu_note_red ? 0xff6a6a : 0x6f7a98, 255, 1, 0);
            }
         }
         {
            char fit[200];
            text_fit(F_TINY, menu_hint ? menu_hint : menu_lr ? "Left / Right: change     B1: next     B2 / Esc: back" : "B1: select     B2 / Esc: back",
                     pw * 19 / 20, fit, sizeof fit);
            text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 220, 1, 0);
         }
         end_frame();
         dirty = 0;
      }
      a = wait_action();
      if (!running) return -1;
      if (a == A_NONE) { SDL_Delay(15); continue; }
      dirty = 1;
      if (a == A_UP) sel = (sel + nitems - 1) % nitems;
      else if (a == A_DOWN) sel = (sel + 1) % nitems;
      else if (a == A_OK) { menu_dir = 0; if (menu_chord && menu_up_held()) return -2; return sel; }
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

/* 0.4.6.2: sleep mode - the screen is handed back, the console is blanked (the monitor loses its signal on
   the Pi's KMS driver) and any pad button, stick move or key wakes it.  The wake press is used up. */
#define VT_TIOCL_UNBLANK 4
#define VT_TIOCL_BLANK 14
static void sleep_display(void)
{
   int tfd, i, restore = 0, woke = 0;
   struct termios saved, raw;
   SDL_Joystick *sj[4];
   int nsj = 0;
   char cmd[2];
   mlog("sleep mode: display off");
   audio_close();               /* SDL_Quit below would leave the menu sounds with a dead device */
   video_close();
   tfd = open("/dev/tty", O_RDWR | O_NOCTTY);
   if (tfd < 0) tfd = open("/dev/tty1", O_RDWR | O_NOCTTY);
   if (tfd >= 0) {
      if (tcgetattr(tfd, &saved) == 0) { raw = saved; raw.c_lflag &= ~(ECHO | ICANON); raw.c_cc[VMIN] = 0; raw.c_cc[VTIME] = 0; tcsetattr(tfd, TCSANOW, &raw); restore = 1; }
      { const char *b = "\033[0m\033[30;40m\033[?25l\033[2J\033[3J\033[H"; if (write(tfd, b, strlen(b)) < 0) {} }
      cmd[0] = VT_TIOCL_BLANK; cmd[1] = 0;
      if (ioctl(tfd, TIOCLINUX, cmd) < 0) mlog("sleep mode: console blank refused (%s); the screen stays black", strerror(errno));
      tcflush(tfd, TCIFLUSH);
   }
   if (SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) == 0) {
      for (i = 0; i < SDL_NumJoysticks() && nsj < 4; i++) { SDL_Joystick *j = SDL_JoystickOpen(i); if (j) sj[nsj++] = j; }
   }
   while (!woke && running) {
      SDL_Event e;
      char b[16];
      if (quit_sig) { running = 0; break; }
      while (SDL_PollEvent(&e)) {
         if (e.type == SDL_JOYBUTTONDOWN) woke = 1;
         else if (e.type == SDL_JOYHATMOTION && e.jhat.value) woke = 1;
         else if (e.type == SDL_JOYAXISMOTION && (e.jaxis.value > 16000 || e.jaxis.value < -16000)) woke = 1;
         else if (e.type == SDL_JOYDEVICEADDED && nsj < 4) { SDL_Joystick *j = SDL_JoystickOpen(e.jdevice.which); if (j) sj[nsj++] = j; }
         else if (e.type == SDL_QUIT) { running = 0; woke = 1; }
      }
      if (tfd >= 0 && read(tfd, b, sizeof b) > 0) woke = 1;    /* a key, or a GPIO switch sending one */
      if (!woke) SDL_Delay(50);
   }
   for (i = 0; i < nsj; i++) SDL_JoystickClose(sj[i]);
   SDL_Quit();
   if (tfd >= 0) {
      cmd[0] = VT_TIOCL_UNBLANK; cmd[1] = 0;
      if (ioctl(tfd, TIOCLINUX, cmd) < 0) { }
      tcflush(tfd, TCIFLUSH);
      if (restore) tcsetattr(tfd, TCSANOW, &saved);
      close(tfd);
   }
   mlog("sleep mode: display on");
   if (!set_hidelaunch) con_show(); 
   if (!video_open()) {
      char why[sizeof exit_why];
      snprintf(why, sizeof why, "%s", exit_why);
      exit_why[0] = 0;
      set_exit_why(1, "couldn't get the screen back after sleep mode - %s", why);
      exit(1);
   }
   audio_open();
   hk_down = 0;
}

static void screensaver(int tab, int sel)
{
   int pick[MAXG], np = 0, i, cur = -1, prev = -1, k = 0, style = set_saverstyle;
   int dx = 0, dy = 0, pdx = 0, pdy = 0, drawn = 0;
   Uint32 slide_at = 0;
   if (style == 3) {
      if (getenv("VANTAGE_FE_KEYS") || getenv("VANTAGE_FE_SHOT") || getenv("VANTAGE_FE_JOYEV")) style = 2;   /* test runs: no real sleep */
      else { sleep_display(); return; }
   }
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

/* ---- 0.4.2: a clean start for another pad.  What a pad has set up: joystick.cfg (System > Configure joystick),
        the per-game and default setups made in VAntAGE's Tab menu (keys/<game>.joy), and the note that the first-run
        offer was shown (.joy-asked).  Reset keeps the first two as .old files and removes the note. ---- */
static int joy_has_settings(void)
{
   DIR *d;
   struct dirent *de;
   int found = exists("joystick.cfg") || exists(".joy-asked") || exists("joypads");
   if (!found && (d = opendir("keys")) != NULL) {
      while ((de = readdir(d)) != NULL) {
         size_t n = strlen(de->d_name);
         if (n > 4 && !strcmp(de->d_name + n - 4, ".joy")) { found = 1; break; }
      }
      closedir(d);
   }
   return found;
}

static int joy_reset_all(void)
{
   DIR *d;
   struct dirent *de;
   int ok = 1;
   if (exists("joystick.cfg") && rename("joystick.cfg", "joystick.cfg.old") != 0 && unlink("joystick.cfg") != 0) ok = 0;
   unlink(".joy-asked");
   if ((d = opendir("joypads")) != NULL) {      /* each pad's saved setup is kept as .old; its "seen" note goes, so it is offered again */
      while ((de = readdir(d)) != NULL) {
         size_t n = strlen(de->d_name);
         char from[300], to[310];
         if (n < 6 || n > 200) continue;
         snprintf(from, sizeof from, "joypads/%s", de->d_name);
         if (!strcmp(de->d_name + n - 5, ".seen")) { if (unlink(from) != 0) ok = 0; }
         else if (!strcmp(de->d_name + n - 4, ".cfg")) {
            snprintf(to, sizeof to, "joypads/%s.old", de->d_name);
            if (rename(from, to) != 0 && unlink(from) != 0) ok = 0;
         }
      }
      closedir(d);
   }
   active_guid[0] = 0;
   if ((d = opendir("keys")) != NULL) {
      while ((de = readdir(d)) != NULL) {
         size_t n = strlen(de->d_name);
         if (n > 4 && n < 200 && !strcmp(de->d_name + n - 4, ".joy")) {
            char from[300], to[310];
            snprintf(from, sizeof from, "keys/%s", de->d_name);
            snprintf(to, sizeof to, "keys/%s.old", de->d_name);
            if (rename(from, to) != 0 && unlink(from) != 0) ok = 0;
         }
      }
      closedir(d);
   }
   return ok;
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
         int pw = (W >= H && W * 4 >= H * 6) ? W * 70 / 100 : W * 92 / 100, rowh = text_h(F_SMALL) * 13 / 10;   /* 4:3 gets the wide panel too */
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
         {  /* a long prompt drops to the smaller font before it is cut short */
            int pf = text_w(F_MED, line) > pw * 9 / 10 ? F_SMALL : F_MED;
            text_fit(pf, line, pw * 9 / 10, fit, sizeof fit);
            text_draw(pf, fit, W / 2, y, 0xf6c445, 255, 1, 1);
         }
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

/* 0.4.2: the first time the menu starts with a pad connected and no joystick setup, say what the default buttons
   are and offer the setup.  Asked once; System > Reset joystick settings makes it ask again. */
static void joy_pads_check(void)
{
   static const char *yn[2] = { "Use the default buttons", "Set up the buttons now" };
   static char note[260];
   int i, prompted = 0;
   char g[40];
   joy_pending = 0;
   if (!njoys || getenv("VANTAGE_FE_KEYS") || getenv("VANTAGE_FE_SHOT")) return;
   if (joy_target < 0 || joy_target >= njoys) joy_target = 0;
   if (!exists("joypads") && (exists("joystick.cfg") || exists(".joy-asked"))) {   /* from before pads were recorded */
      pad_guid(joys[joy_target], g, sizeof g);
      snprintf(active_guid, sizeof active_guid, "%s", g);
      if (exists("joystick.cfg")) pad_store(g); else pad_mark_seen(g);
   }
   {  /* a queued stick report must not scroll the offer: drop them, and every pad earns its direction again */
      SDL_JoystickUpdate();
      SDL_PumpEvents();
      SDL_FlushEvents(SDL_JOYAXISMOTION, SDL_JOYHATMOTION);
      for (i = 0; i < njoys; i++) { joylive[i] = 0; joyopened[i] = SDL_GetTicks(); }
   }
   for (i = 0; i < njoys; i++) {
      int few, pick;
      pad_guid(joys[i], g, sizeof g);
      if (pad_known(g)) continue;
      pad_mark_seen(g);
      padroles(joys[i], &defroles);
      few = defroles.back < 0 || defroles.start < 0;
      if (few)
         snprintf(note, sizeof note, "This pad has only %d buttons: no SELECT + START to reach the System menu - set the buttons up",
                  SDL_JoystickNumButtons(joys[i]));
      else
         snprintf(note, sizeof note, "Default: button 0 selects, 1 is options, SELECT (%d) + START (%d) = System menu / leave a game",
                  defroles.back, defroles.start);
      menu_note = note;
      pick = menu("Gamepad found", yn, 2, few ? 1 : 0);
      menu_note = NULL;
      mlog("new pad %s (%s, %d buttons): %s", SDL_JoystickName(joys[i]) ? SDL_JoystickName(joys[i]) : "?", g,
           SDL_JoystickNumButtons(joys[i]), pick == 1 ? "set up the buttons" : "default buttons");
      pad_apply(g);                       /* a new pad starts from the default buttons */
      if (pick == 1) joystick_setup();    /* saving records the setup for this pad */
      prompted = 1;
      joy_target = i;
   }
   if (!prompted) {                       /* a pad seen before: its own setup comes back */
      pad_guid(joys[joy_target], g, sizeof g);
      if (strcmp(g, active_guid)) {
         pad_apply(g);
         padroles(joys[joy_target], &defroles);
         mlog("pad %s (%s): its saved settings %s", SDL_JoystickName(joys[joy_target]) ? SDL_JoystickName(joys[joy_target]) : "?", g,
              jcfg ? "restored" : "are the default buttons");
      }
   }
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
static void roms_refresh(void)  /* the ROM folder changed (another folder, or ROMs added / removed remotely) */
{
   int i;
   for (i = 0; i < ngames; i++)
      if (games[i].kind == 'S') games[i].have = roms_present(games[i].name) || (games[i].parent[0] && roms_present(games[i].parent));
   list_stale = 1;
}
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
      snprintf(rom_dir, sizeof rom_dir, "%s", cur);
      roms_refresh();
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

/* 0.4.2: player controls from USB (the default), or from a keyboard / joystick wired to the GPIO locations.
   gpio.cfg's "enabled=" line is the setting; vantage-gpio.service reads it (see source/gpio/vantage-gpio.c). */
static int gpio_enabled(void)
{
   FILE *f = fopen("gpio.cfg", "r");
   char line[200], v[32];
   int on = 0;
   if (!f) return 0;
   while (fgets(line, sizeof line, f))
      if (sscanf(line, " enabled = %31s", v) == 1) { on = !strcasecmp(v, "yes") || !strcmp(v, "1"); break; }
   fclose(f);
   return on;
}
static int gpio_has_pins(void)       /* at least one switch given a GPIO number */
{
   FILE *f = fopen("gpio.cfg", "r");
   char line[200], k[40];
   int n, any = 0;
   if (!f) return 0;
   while (fgets(line, sizeof line, f))
      if (sscanf(line, " %39[a-z0-9_] = %d", k, &n) == 2 && strcmp(k, "debounce_ms") && strcmp(k, "enabled")) any = 1;
   fclose(f);
   return any;
}
static int gpio_set_enabled(int on)   /* rewrite gpio.cfg with the enabled= line changed, the rest kept as it was */
{
   FILE *f = fopen("gpio.cfg", "r"), *o;
   char line[400], v[32], **keep = NULL;
   int n = 0, i, done = 0, ok = 1;
   if (f) {
      while (fgets(line, sizeof line, f)) {
         char **nk = realloc(keep, (size_t)(n + 1) * sizeof *keep);
         if (!nk) { ok = 0; break; }
         keep = nk;
         if (!done && sscanf(line, " enabled = %31s", v) == 1) { snprintf(line, sizeof line, "enabled=%s\n", on ? "yes" : "no"); done = 1; }
         keep[n++] = strdup(line);
      }
      fclose(f);
   }
   if (!(o = fopen("gpio.cfg.tmp", "w"))) ok = 0;
   if (ok) {
      if (!done) fprintf(o, "enabled=%s\n", on ? "yes" : "no");
      for (i = 0; i < n; i++) fputs(keep[i], o);
      if (fclose(o) != 0) ok = 0;
      if (ok && rename("gpio.cfg.tmp", "gpio.cfg") != 0) ok = 0;
   }
   for (i = 0; i < n; i++) free(keep[i]);
   free(keep);
   return ok;
}
static int sudo_ctl(const char *what, const char *unit) { char c[160]; snprintf(c, sizeof c, "sudo -n systemctl %s %s.service >/dev/null 2>&1", what, unit); return system(c) == 0; }
static const char *controls_name(void) { return gpio_enabled() ? "GPIO keyboard / joystick" : "USB (default)"; }

static void controls_cycle(void)      /* USB <-> GPIO keyboard / joystick */
{
   int on = !gpio_enabled();
   if (on && !exists("vantage-gpio")) { say(1, "The GPIO program isn't installed - run install.sh again"); return; }
   if (on && !gpio_has_pins()) { say(1, "gpio.cfg has no locations - use System > Set up the GPIO locations"); return; }
   if (!gpio_set_enabled(on)) { say(1, "Couldn't save gpio.cfg (folder not writable?)"); return; }
   mlog("player controls: %s", on ? "GPIO" : "USB");
   if (!sudo_ctl(on ? "restart" : "stop", "vantage-gpio"))
      say(1, on ? "Saved, but the GPIO service wouldn't start - see: journalctl -u vantage-gpio" : "Saved, but the GPIO service wouldn't stop - it stops at the next reboot");
   else
      say(0, on ? "Player controls: GPIO keyboard / joystick on (USB devices still work)" : "Player controls: USB");
}

/* ---- 0.4.2: the GPIO setup page.  While its screen is open the menu serves gpio-config.html on the local network
        (port 8080), so the pins can be set up from a phone or computer; "Save to Pi" needs the PIN shown on this screen.
        It serves only that page and gpio.cfg, writes only a gpio.cfg that passes the check below, and stops when the
        screen is left. ---- */
static int gfn_index(const char *k);
static int sk_index(const char *k);
static int web_cfg_ok(const char *b, size_t n)   /* every line: blank, a # comment, or a known key = a plain value */
{
   static const char *const keys[] = { "enabled", "active", "debounce_ms", "chip", "p1_up", "p1_down", "p1_left", "p1_right", "p1_b1", "p1_b2",
      "p1_b3", "p1_start", "p1_coin", "p2_up", "p2_down", "p2_left", "p2_right", "p2_b1", "p2_b2", "p2_b3", "p2_start", "p2_coin",
      "esc", "enter", "tab", "pause", "reset", NULL };
   size_t i = 0;
   while (i < n) {
      char line[160], k[40], v[100];
      size_t l = 0;
      int ok = 0, j;
      while (i < n && b[i] != '\n') { if (l < sizeof line - 1) line[l++] = b[i]; i++; }
      i++;
      line[l] = 0;
      { char *c = line; while (*c == ' ' || *c == '\t' || *c == '\r') c++; if (!*c || *c == '#') continue; }
      if (sscanf(line, " %39[a-z0-9_] = %99[^\r\n#]", k, v) != 2) return 0;
      for (j = 0; keys[j]; j++) if (!strcmp(k, keys[j])) ok = 1;
      if (!strcmp(k, "shift") || !strncmp(k, "shift_", 6)) {          /* 0.4.2: the shift switch and its shifted keys */
         char *e = v + strlen(v);
         int fi;
         while (e > v && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
         fi = gfn_index(!strcmp(k, "shift") ? v : k + 6);
         if (!strcmp(k, "shift") && !strcmp(v, "none")) continue;
         if (fi < 0) return 0;
         if (strcmp(k, "shift") && sk_index(v) < 0) return 0;
         continue;
      }
      if (!ok) return 0;
      if (!strcmp(k, "chip")) { if (strncmp(v, "/dev/gpiochip", 13) || strlen(v) > 20) return 0; }
      else if (!strcmp(k, "enabled") || !strcmp(k, "active")) { if (!(strstr(v, "yes") || strstr(v, "no") || strstr(v, "high") || strstr(v, "low"))) return 0; }
      else { char *e; long x = strtol(v, &e, 10); while (*e == ' ' || *e == '\t') e++; if (*e || x < 0 || x > 63) return 0; }
   }
   return 1;
}

static void web_ip(char *out, size_t n)
{
   struct ifaddrs *ifa, *p;
   snprintf(out, n, "this-pi");
   if (getifaddrs(&ifa) != 0) return;
   for (p = ifa; p; p = p->ifa_next)
      if (p->ifa_addr && p->ifa_addr->sa_family == AF_INET && !(p->ifa_flags & 8 /* IFF_LOOPBACK */)) {
         inet_ntop(AF_INET, &((struct sockaddr_in *)p->ifa_addr)->sin_addr, out, (socklen_t)n);
         break;
      }
   freeifaddrs(ifa);
}

/* what the remote page may save as gpio.cfg: returns an HTTP status (called from the server's thread) */
static int rw_gpio_post(const char *body, size_t n, const char **msg)
{
   int was;
   FILE *f;
   if (!web_cfg_ok(body, n)) { *msg = "that isn't a valid gpio.cfg"; return 400; }
   was = gpio_enabled();    /* the page changes the locations; the mode is chosen in the menu */
   f = fopen("gpio.cfg.tmp", "w");
   if (!f || fwrite(body, 1, n, f) != n || fclose(f) != 0 || rename("gpio.cfg.tmp", "gpio.cfg") != 0) { *msg = "couldn't write gpio.cfg"; return 500; }
   gpio_set_enabled(was);
   if (was) sudo_ctl("restart", "vantage-gpio");
   mlog("gpio.cfg saved from the remote page");
   *msg = was ? "saved - the GPIO controls restarted" : "saved - choose GPIO in System > Player controls on the Pi to use it";
   return 200;
}

static void rw_log(const char *what, const char *name) { mlog("remote access: %s %s", what, name); }

#include "vt_remote.h"

/* System > Remote access: the HTTPS page for captures, ROMs and the GPIO setup, served while this screen is open */
static void remote_screen(void)
{
   char u[80], pn[40], ip[48], fp[48];
   const char *items[4];
   int port = 0;
   if (!exists("remote.html") || !exists("gpio-config.html")) { say(1, "remote.html is missing - run install.sh again"); return; }
   {
      static char samp[200];
      if (!vcfg_get("samples", samp, sizeof samp) || !*samp) snprintf(samp, sizeof samp, "sounds");
      if (!rw_start(&port, rom_dir, samp)) { say(1, "Couldn't start remote access (no network port free, or the certificate couldn't be made)"); return; }
   }
   web_ip(ip, sizeof ip);
   snprintf(u, sizeof u, "Open  https://%s:%d", ip, port);
   snprintf(pn, sizeof pn, "PIN: %s", rw_pin);
   snprintf(fp, sizeof fp, "Certificate: %.11s...", rw_fp);
   items[0] = u; items[1] = pn; items[2] = fp; items[3] = "Stop remote access";
   mlog("remote access on https://%s:%d", ip, port);
   menu_note = "Local network only. The browser warns once about the certificate.";
   for (;;) { int sel = menu("Remote access", items, 4, 3); if (sel == 3 || sel < 0 || !running) break; }
   menu_note = NULL;
   rw_stop();
   if (rw_changed) { rw_changed = 0; roms_refresh(); }
   mlog("remote access stopped");
}

/* the profile files, sorted: names (without .cfg) into names[], returns how many */
static int prof_list(char names[][28], int max)
{
   DIR *d = opendir("gpio-profiles");
   struct dirent *de;
   int n = 0, i, j;
   if (!d) return 0;
   while ((de = readdir(d)) != NULL && n < max) {
      size_t l = strlen(de->d_name);
      char nm[28];
      if (l < 5 || l > 27 || strcmp(de->d_name + l - 4, ".cfg")) continue;
      snprintf(nm, sizeof nm, "%.*s", (int)(l - 4), de->d_name);
      if (prof_name_ok(nm)) snprintf(names[n++], 28, "%s", nm);
   }
   closedir(d);
   for (i = 1; i < n; i++) for (j = i; j > 0 && strcasecmp(names[j - 1], names[j]) < 0 ? 0 : (j > 0 && strcasecmp(names[j - 1], names[j]) > 0); j--) {
      char t[28]; snprintf(t, sizeof t, "%s", names[j]); snprintf(names[j], 28, "%s", names[j - 1]); snprintf(names[j - 1], 28, "%s", t);
   }
   return n;
}

/* 0.4.2: save, load and delete GPIO keymap profiles, and give a game its own.  Returns 1 if a profile was loaded into the
   screen's working keymap (the caller then offers to save it as the keymap in use). */
static int profiles_screen(int *pin)
{
   static char names[40][28];
   int sel = 0, loaded = 0;
   for (;;) {
      const char *items[5];
      char note[160];
      int n = prof_list(names, 40), r, i;
      items[0] = "Load a profile...";
      items[1] = "Save the current keymap as...";
      items[2] = "Delete a profile...";
      items[3] = "Set a game's profile...";
      items[4] = "Back";
      snprintf(note, sizeof note, "%d saved. Games with a profile use it while they run; every other game uses the keymap saved from the GPIO screen.", n);
      menu_note = note;
      r = menu("Keymap profiles", items, 5, sel);
      menu_note = NULL;
      if (r < 0 || r == 4 || !running) return loaded;
      sel = r;
      if (r == 1) {
         char buf[32] = "", fname[64], name2[40];
         FILE *o;
         if (!text_entry("Save keymap profile", "Name it, then Save. Letters, numbers, space, - and _", buf, 24, "", "Revert")) continue;
         for (i = 0; buf[i]; i++) if (!((buf[i] >= 'A' && buf[i] <= 'Z') || (buf[i] >= 'a' && buf[i] <= 'z') || (buf[i] >= '0' && buf[i] <= '9') || buf[i] == '-' || buf[i] == '_' || buf[i] == ' ')) buf[i] = '_';
         if (!prof_name_ok(buf)) { say(1, "That name can't be used"); continue; }
         snprintf(fname, sizeof fname, "gpio-profiles/%s.cfg", buf);
         if (access(fname, F_OK) == 0) {
            static const char *yn[2] = { "Yes, replace it", "No" };
            snprintf(name2, sizeof name2, "Replace %s?", buf);
            if (menu(name2, yn, 2, 1) != 0) continue;
         }
         mkdir("gpio-profiles", 0755);
         if (!(o = fopen(fname, "w"))) { say(1, "Couldn't save the profile (folder not writable?)"); continue; }
         fprintf(o, "# pi-VAntAGE GPIO keymap profile: the locations, the shift switch and the shifted keys\n");
         gpio_write_mapping(o, pin);
         if (fclose(o) != 0) say(1, "Couldn't save the profile"); else say(0, "Saved profile: %s", buf);
      } else if (r == 0 || r == 2) {
         const char *pl[41];
         int k;
         if (n == 0) { say(1, "No profiles saved yet"); continue; }
         for (i = 0; i < n; i++) pl[i] = names[i];
         k = menu(r == 0 ? "Load which profile?" : "Delete which profile?", pl, n, 0);
         if (k < 0 || !running) continue;
         if (r == 0) {
            char fname[64];
            snprintf(fname, sizeof fname, "gpio-profiles/%s.cfg", names[k]);
            gpio_load_file(fname, pin);
            loaded = 1;
            say(0, "Loaded %s. Choose Save to make it the keymap in use", names[k]);
         } else {
            static const char *yn[2] = { "Yes, delete it", "No, keep it" };
            char fname[64], t[60], cur[64];
            snprintf(t, sizeof t, "Delete %s?", names[k]);
            if (menu(t, yn, 2, 1) != 0) continue;
            snprintf(fname, sizeof fname, "gpio-profiles/%s.cfg", names[k]);
            if (unlink(fname) != 0) { say(1, "Couldn't delete it"); continue; }
            for (i = 0; i < ngames; i++) if (gg_get(games[i].name, cur, sizeof cur) && !strcmp(cur, names[k])) gg_set(games[i].name, "");
            say(0, "Deleted %s", names[k]);
         }
      } else if (r == 3) {
         static int gl[MAXG];
         static char lab[MAXG][130];
         const char *gi[MAXG];
         int ng = 0, k, gsel = 0;
         for (i = 0; i < ngames; i++) if (games[i].kind == 'S' && games[i].have) gl[ng++] = i;
         if (!ng) { say(1, "No games are installed yet"); continue; }
         for (;;) {
            const char *pl[42];
            int pk;
            for (k = 0; k < ng; k++) {
               char cur[64];
               snprintf(lab[k], sizeof lab[k], "%s%s%s", games[gl[k]].desc, gg_get(games[gl[k]].name, cur, sizeof cur) ? "  >  " : "", cur[0] ? cur : "");
               gi[k] = lab[k];
            }
            menu_note = "Pick a game, then the profile it uses while it runs";
            k = menu("Set a game's profile", gi, ng, gsel);
            menu_note = NULL;
            if (k < 0 || !running) break;
            gsel = k;
            pl[0] = "Default keymap (no profile)";
            for (i = 0; i < n; i++) pl[i + 1] = names[i];
            pk = menu(games[gl[k]].desc, pl, n + 1, 0);
            if (pk < 0 || !running) continue;
            if (pk > 0 && !exists("gpio-profiles")) { say(1, "No profiles saved yet"); continue; }
            if (!gg_set(games[gl[k]].name, pk == 0 ? "" : names[pk - 1])) say(1, "Couldn't save gpio-games.cfg (folder not writable?)");
         }
      }
   }
}

/* ---- 0.4.2: the GPIO location setup screen.  Pick each function from the list, move around a drawing of the Pi's 40-pin header
        and press B1 on the pin you wired it to.  Everything is sized from the screen's width and height, so it fits a 4:3
        CRT as well as a widescreen.  Hidden: Shift+W on a keyboard, or Start three times quickly, serves the same setup in a
        browser on the network (remote_screen). ---- */
typedef struct { const char *key, *name; int grp; SDL_Scancode sc; } GFUNC;
#define NGF 23
static const GFUNC gfn[NGF] = {
   { "p1_up", "P1 Up", 0, SDL_SCANCODE_UP },      { "p1_down", "P1 Down", 0, SDL_SCANCODE_DOWN },
   { "p1_left", "P1 Left", 0, SDL_SCANCODE_LEFT }, { "p1_right", "P1 Right", 0, SDL_SCANCODE_RIGHT },
   { "p1_b1", "P1 B1", 0, SDL_SCANCODE_LCTRL },   { "p1_b2", "P1 B2", 0, SDL_SCANCODE_LALT },
   { "p1_b3", "P1 B3", 0, SDL_SCANCODE_SPACE },   { "p1_start", "P1 Start", 0, SDL_SCANCODE_1 },
   { "p1_coin", "P1 Coin", 0, SDL_SCANCODE_5 },
   { "p2_up", "P2 Up", 1, SDL_SCANCODE_R },       { "p2_down", "P2 Down", 1, SDL_SCANCODE_F },
   { "p2_left", "P2 Left", 1, SDL_SCANCODE_D },   { "p2_right", "P2 Right", 1, SDL_SCANCODE_G },
   { "p2_b1", "P2 B1", 1, SDL_SCANCODE_A },       { "p2_b2", "P2 B2", 1, SDL_SCANCODE_S },
   { "p2_b3", "P2 B3", 1, SDL_SCANCODE_Q },       { "p2_start", "P2 Start", 1, SDL_SCANCODE_2 },
   { "p2_coin", "P2 Coin", 1, SDL_SCANCODE_6 },
   { "esc", "Esc", 2, SDL_SCANCODE_ESCAPE },      { "enter", "Enter", 2, SDL_SCANCODE_RETURN },
   { "tab", "Tab", 2, SDL_SCANCODE_TAB },         { "pause", "Pause", 2, SDL_SCANCODE_P },
   { "reset", "Reset", 2, SDL_SCANCODE_F3 }
};
static const int gdef[NGF] = { 18, 23, 24, 25, 8, 7, 12, 16, 20,  17, 27, 22, 10, 9, 11, 5, 6, 13,  -1, -1, -1, -1, -1 };
/* BCM GPIO number at each physical header pin (1..40); -1 where the pin isn't a GPIO */
static const int pinbcm[41] = { -1, -1, -1, 2, -1, 3, -1, 4, 14, -1, 15, 17, 18, 27, -1, 22, 23, -1, 24, 10, -1, 9, 25, 11, 8, -1, 7,
                                0, 1, 5, -1, 6, 12, 13, -1, 19, 16, 26, 20, -1, 21 };
enum { PK_OK, PK_GND, PK_PWR, PK_AVOID, PK_ID };
static int pin_kind(int p)
{
   int b = pinbcm[p];
   if (p == 6 || p == 9 || p == 14 || p == 20 || p == 25 || p == 30 || p == 34 || p == 39) return PK_GND;
   if (p == 1 || p == 2 || p == 4 || p == 17) return PK_PWR;
   if (p == 27 || p == 28) return PK_ID;
   if (b == 2 || b == 3 || b == 14 || b == 15) return PK_AVOID;
   return PK_OK;
}
static int bcm_pin(int g) { int p; for (p = 1; p <= 40; p++) if (pinbcm[p] == g) return p; return 0; }

/* 0.4.2: the shift switch and the shifted keys.  g_shift is the function that acts as the shift key (-1 none); g_sk[f] is the key
   function f sends while shift is held (0 = nothing set, else 1 + the index in sk_name).  The names are the ones vantage-gpio reads. */
static int g_shift = -1;
static int g_sk[NGF];
static const char *sk_name[] = { "esc", "enter", "tab", "pause", "reset", "f1", "f2", "f4", "f5", "f6", "f7", "f8", "f9", "f10", "f11", "f12",
                                 "space", "backspace", "up", "down", "left", "right", "lctrl", "lalt",
                                 "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "y", "n" };
static const char *sk_label[] = { "Esc", "Enter", "Tab", "P (pause)", "F3 (reset)", "F1", "F2", "F4", "F5", "F6", "F7", "F8", "F9", "F10",
                                  "F11", "F12", "Space", "Backspace", "Up", "Down", "Left", "Right", "Left Ctrl", "Left Alt",
                                  "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "Y", "N" };
#define NSK ((int)(sizeof sk_name / sizeof sk_name[0]))
static int gfn_index(const char *k) { int i; for (i = 0; i < NGF; i++) if (!strcmp(k, gfn[i].key)) return i; return -1; }
static int sk_index(const char *k) { int i; for (i = 0; i < NSK; i++) if (!strcmp(k, sk_name[i])) return i; return -1; }

/* the mapping lines of one file (gpio.cfg or a profile): the pins, the shift switch and the shifted keys */
static void gpio_load_file(const char *path, int *pin)
{
   FILE *f = fopen(path, "r");
   char line[300], k[40], v[60];
   int n, i;
   for (i = 0; i < NGF; i++) { pin[i] = f ? -1 : gdef[i]; g_sk[i] = 0; }
   g_shift = -1;
   if (!f) return;
   while (fgets(line, sizeof line, f)) {
      if (sscanf(line, " %39[a-z0-9_] = %59[^\r\n# ]", k, v) != 2) continue;
      if (!strcmp(k, "shift")) { g_shift = gfn_index(v); continue; }
      if (!strncmp(k, "shift_", 6)) { int fi = gfn_index(k + 6), ki = sk_index(v); if (fi >= 0 && ki >= 0) g_sk[fi] = ki + 1; continue; }
      n = atoi(v);
      for (i = 0; i < NGF; i++) if (!strcmp(k, gfn[i].key) && n >= 0 && n <= 63 && (n > 0 || v[0] == '0')) pin[i] = n;
   }
   fclose(f);
}
static void gpio_load(int *pin) { gpio_load_file("gpio.cfg", pin); }

static void gpio_write_mapping(FILE *o, const int *pin)
{
   int i;
   for (i = 0; i < NGF; i++) if (pin[i] >= 0) fprintf(o, "%s=%d\n", gfn[i].key, pin[i]);
   if (g_shift >= 0) {
      fprintf(o, "shift=%s\n", gfn[g_shift].key);
      for (i = 0; i < NGF; i++) if (g_sk[i] > 0 && i != g_shift) fprintf(o, "shift_%s=%s\n", gfn[i].key, sk_name[g_sk[i] - 1]);
   }
}

static int gpio_save(const int *pin)       /* the other lines of gpio.cfg (enabled, debounce, comments) stay as they are */
{
   FILE *f = fopen("gpio.cfg", "r"), *o;
   char line[400], k[40];
   int i, ok = 1;
   if (!(o = fopen("gpio.cfg.tmp", "w"))) { if (f) fclose(f); return 0; }
   if (f) {
      while (fgets(line, sizeof line, f)) {
         char *c = line;
         int isfn = 0;
         while (*c == ' ' || *c == '\t' || *c == '#') c++;
         if (sscanf(c, "%39[a-z0-9_] =", k) == 1) {
            for (i = 0; i < NGF; i++) if (!strcmp(k, gfn[i].key)) isfn = 1;
            if (!strcmp(k, "shift") || !strncmp(k, "shift_", 6)) isfn = 1;
         }
         if (isfn || !strncmp(line, "# Player 1", 10) || !strncmp(line, "# Player 2", 10) || !strncmp(line, "# Extra keys", 12) ||
             !strncmp(line, "# Pins (written", 15) || !strncmp(line, "# Locations (written", 20) || !strncmp(line, "# Shift", 7)) continue;
         fputs(line, o);
      }
      fclose(f);
   } else fputs("enabled=no\n", o);
   fputs("\n# Locations (written by the setup screen; the numbers are BCM GPIO numbers)\n", o);
   gpio_write_mapping(o, pin);
   if (fclose(o) != 0) ok = 0;
   if (ok && rename("gpio.cfg.tmp", "gpio.cfg") != 0) ok = 0;
   if (ok && gpio_enabled()) sudo_ctl("restart", "vantage-gpio");
   return ok;
}

static Uint32 gcol(int grp) { return grp == 0 ? 0x35d46b : grp == 1 ? 0x3d9bff : 0xd070ff; }

/* light each function as its switch is pressed; needs the GPIO controls on and the config saved */
/* ---- 0.4.2: the input test.  The GPIO service (vantage-gpio) is told to stop sending keys and to report which header pins are closed
   to ground (gpio-state); the pins are matched here against the screen's own, unsaved, assignments.  Closing a pin to GND with a test
   lead lights the function it is set to and circles the pin on the header; a pin with no function shows too. ---- */
static int gpio_state_read(unsigned long *counter, unsigned long *mask, int *nlines)
{
   FILE *f = fopen("gpio-state", "r");
   char tag[40];
   unsigned long c = 0, m = 0;
   int n = 0, ok;
   if (!f) return 0;
   ok = fscanf(f, "%39s %lu %lx %d", tag, &c, &m, &n) == 4 && !strcmp(tag, "vantage-gpio-state");
   fclose(f);
   if (ok) { *counter = c; *mask = m; *nlines = n; }
   return ok;
}

static void gpio_test_screen(const int *pin)
{
   int down[NGF] = { 0 }, dirty = 1, i, ever = 0, heard = 0, nlines = 0, pressed = 0;
   unsigned long counter = 0, mask = 0, shown_mask = 1UL << 31;
   Uint32 t0 = SDL_GetTicks(), last = t0, lastbeat = t0;
   char msg[200] = "";
   int fcoin = -1, fstart = -1, canexit;          /* the way out: P1 Coin + P1 Start held for 0.7 s */
   Uint32 combo = 0;
   int restarted = 0;                             /* the service was found silent and restarted once */
   FILE *tm = fopen("gpio-testmode", "w");
   if (!tm) { say(1, "Couldn't start the input test (folder not writable?)"); return; }
   fclose(tm);
   if (!gpio_enabled()) sudo_ctl("restart", "vantage-gpio");     /* off: the service runs only for the test and stops afterwards */
   for (i = 0; i < NGF; i++) { if (!strcmp(gfn[i].key, "p1_coin")) fcoin = i; if (!strcmp(gfn[i].key, "p1_start")) fstart = i; }
   canexit = fcoin >= 0 && fstart >= 0 && pin[fcoin] >= 0 && pin[fstart] >= 0;
   for (;;) {
      SDL_Event e;
      unsigned long c2, m2;
      int n2;
      Uint32 now = SDL_GetTicks();
      if (quit_sig) { running = 0; break; }
      while (SDL_PollEvent(&e)) {
         if (e.type == SDL_QUIT) { running = 0; goto done; }
         /* no time-out ends the test. The way out: the GPIO combo below, or from the USB side a keyboard
            Esc / Backspace / Q, or the USB joystick's Start button (Coin/Select stays free for the Coin + Up screen capture) */
         if (e.type == SDL_KEYDOWN && !e.key.repeat && (e.key.keysym.sym == SDLK_ESCAPE || e.key.keysym.sym == SDLK_BACKSPACE || e.key.keysym.sym == SDLK_q)) goto done;
         if (e.type == SDL_JOYBUTTONDOWN) {
            int ja;
            joylive_button(e.jbutton.which);
            pad_roles_of(e.jbutton.which);
            ja = jbutton_action(e.jbutton.button);
            if (ja == A_TAB) goto done;            /* Start: Coin/Select stays free for Coin + Up, the screen capture */
         }
      }
      if (gpio_state_read(&c2, &m2, &n2)) {
         if (c2 != counter || !heard) lastbeat = now;
         counter = c2; nlines = n2; heard = 1;
         if (m2 != mask) { mask = m2; if (mask) { ever = 1; last = now; } dirty = 1; }
      } else if (heard && now - lastbeat > 3000) { heard = 0; dirty = 1; }
      if (!heard && !restarted && now - t0 > 4000) { restarted = 1; sudo_ctl("restart", "vantage-gpio"); t0 = now; }   /* a service that has died is started again */
      if (canexit && (mask >> pin[fcoin] & 1) && (mask >> pin[fstart] & 1)) { if (!combo) combo = now; else if (now - combo >= 700) break; }
      else combo = 0;
      if (now - lastbeat > 0 && (now - t0) / 5000 != (now - 20 - t0) / 5000) utime("gpio-testmode", NULL);   /* tells the service the test is still open */
      if ((now - t0) / 500 != (now - 20 - t0) / 500) dirty = 1;       /* the hints change with time */
      if (dirty) {
         int pw = W - W / 25, ph = H - H / 25, px = (W - pw) / 2, py = (H - ph) / 2, g, k, p;
         int top = py + text_h(F_BIG) * 3 / 2, ybot = py + ph - text_h(F_TINY) * 4;
         int lw = pw * 60 / 100, cols = 3, cw = lw / cols, rh = (ybot - top) / 9;
         int hx = px + pw * 66 / 100, pitch = (ybot - top) / 21, sz = pitch * 7 / 10, cxl = hx + pitch * 3, cxr = hx + pitch * 3 + sz * 4;
         char fit[220];
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 170);
         panel(px, py, pw, ph, 0x0c1226, 245);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, "Input test", W / 2, py + text_h(F_BIG) / 3, 0xf6c445, 255, 1, 1);
         for (i = 0; i < NGF; i++) down[i] = pin[i] >= 0 && (mask >> pin[i] & 1);
         for (g = 0; g < cols; g++) {
            int n = 0;
            for (i = 0; i < NGF; i++) {
               char t[64], t2[64];
               int x, y;
               if (gfn[i].grp != g) continue;
               x = px + W / 80 + g * cw; y = top + n * rh; n++;
               if (n > 9) break;
               panel(x, y, cw * 93 / 100, rh * 9 / 10, down[i] ? gcol(g) : 0x1a2340, down[i] ? 255 : 200);
               snprintf(t, sizeof t, "%s", gfn[i].name);
               text_fit(F_TINY, t, cw * 93 / 100 - W / 60, t2, sizeof t2);
               text_draw(F_TINY, t2, x + W / 120, y + (rh * 9 / 10 - text_h(F_TINY)) / 2, down[i] ? 0x000000 : (pin[i] >= 0 ? 0xe6edf3 : 0x6f7a98), 255, 0, 0);
            }
         }
         panel(cxl - pitch * 3, top - pitch / 2, cxr - cxl + sz + pitch * 6, pitch * 21, 0x161b22, 255);   /* wide enough for "GPIO 17" */
         for (p = 1; p <= 40; p++) {
            int col = (p - 1) % 2, row = (p - 1) / 2, x = col ? cxr : cxl, y = top + row * pitch + pitch / 8, used = -1, closed = 0;
            Uint32 c;
            char lab[16];
            if (pinbcm[p] >= 0) { for (k = 0; k < NGF; k++) if (pin[k] >= 0 && pinbcm[p] == pin[k]) used = k; closed = (mask >> pinbcm[p]) & 1; }
            switch (pin_kind(p)) {
            case PK_GND: c = 0x8a8f98; snprintf(lab, sizeof lab, "GND"); break;
            case PK_PWR: c = 0xff5a5a; snprintf(lab, sizeof lab, "%s", (p == 2 || p == 4) ? "5V" : "3V3"); break;
            case PK_ID:  c = 0xf0b429; snprintf(lab, sizeof lab, "ID"); break;
            default: c = used >= 0 ? gcol(gfn[used].grp) : 0x4a4f58; snprintf(lab, sizeof lab, "GPIO %d", pinbcm[p]);   /* 0.4.7: "GPIO 17", so it is not mistaken for a header location number */
            }
            panel(x, y, sz, sz, closed ? 0xf6c445 : c, 255);
            if (closed) frame_rect(x - 4, y - 4, sz + 8, sz + 8, used >= 0 ? 0xffffff : 0xf0b429, 255, 3);
            text_draw(F_TINY, lab, col ? x + sz + W / 200 + 2 : x - W / 200 - 2, y + (sz - text_h(F_TINY)) / 2, closed ? 0xf6c445 : 0x8b949e, 255, col ? 0 : 2, 0);
         }
         /* what is closed right now, in words */
         msg[0] = 0; pressed = 0;
         for (k = 2; k <= 27 && pressed < 3; k++) {
            int fn = -1;
            if (!((mask >> k) & 1)) continue;
            for (i = 0; i < NGF; i++) if (pin[i] == k) fn = i;
            if (fn >= 0) snprintf(msg + strlen(msg), sizeof msg - strlen(msg), "%s%s GPIO%d location %d", pressed ? "  |  " : "", gfn[fn].name, k, bcm_pin(k));
            else snprintf(msg + strlen(msg), sizeof msg - strlen(msg), "%sGPIO%d (location %d): no function", pressed ? "  |  " : "", k, bcm_pin(k));
            pressed++;
         }
         if (!pressed) {
            if (!heard && now - t0 > 4000) snprintf(msg, sizeof msg, "The GPIO service isn't answering. Check: journalctl -u vantage-gpio (run install.sh again if it isn't installed)");
            else if (!heard) snprintf(msg, sizeof msg, "Starting the GPIO service...");
            else if (!ever && now - t0 > 5000)
               snprintf(msg, sizeof msg, "No switch seen yet. Watching %d locations: check the lead, a ground (GND) location, and that the location isn't 14 or 15 (serial console)", nlines);
            else if (ever) snprintf(msg, sizeof msg, "Nothing closed now");
            else snprintf(msg, sizeof msg, "Touch a test lead from a GND location to a GPIO location, or press a switch");
         }
         text_fit(F_TINY, msg, pw - W / 20, fit, sizeof fit);
         text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3, pressed ? 0xf6c445 : (heard && ever ? 0x8890a8 : (heard || now - t0 < 4000 ? 0x8890a8 : 0xf0b429)), 255, 1, 0);
         text_fit(F_TINY, canexit ? "To finish: Esc / joystick Start, or hold GPIO P1 Coin + P1 Start for 0.7 s" : "To finish: press Esc or the joystick Start button", pw - W / 20, fit, sizeof fit);
         text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 200, 1, 0);
         end_frame();
         dirty = 0;
         shown_mask = mask;
      }
      (void)shown_mask;
      SDL_Delay(20);
   }
done:
   unlink("gpio-testmode");
   (void)lastbeat;
}

/* A 5 V wire on a GPIO location can destroy the Pi: ask every time before the pins are saved */
static int gpio_save_confirmed(const int *pin)
{
   static const char *ok[2] = { "Yes, save", "Cancel" };
   int r;
   menu_note = "Check that nothing is connected to a 5V location";
   menu_note_red = 1;
   r = menu("Save the GPIO locations?", ok, 2, 1);
   menu_note = NULL; menu_note_red = 0;
   if (r != 0) return 0;
   if (gpio_save(pin)) return 1;
   say(1, "Couldn't save gpio.cfg (folder not writable?)");
   return 0;
}

static void gpio_screen(void)
{
   int pin[NGF], sel = 0, picking = 0, cp = 1, dirty = 1, changed = 0, i, top = 0, tabs = 0, col = 0;
   Uint32 tab_t = 0;
   char msg[160] = "";
   const int nrows = NGF + 5;           /* the shift key, the functions, then Profiles, Test wiring, Default pins, Save */
   gpio_load(pin);
   for (;;) {
      int a;
      if (gen_poll()) dirty = 1;
      if (dl_poll()) dirty = 1;
      if (dirty) {
         int pw = W - W / 25, ph = H - H / 25, px = (W - pw) / 2, py = (H - ph) / 2;
         int fi = F_SMALL, rowh, nvis, listx = px + pw / 40, listw = pw * 57 / 100, hx = px + pw * 60 / 100, hw = pw * 38 / 100;
         int ytop = py + text_h(F_BIG) * 3 / 2, ybot = py + ph - text_h(F_TINY) * 3, pitch, p, y;
         int usable = ybot - ytop;
         rowh = text_h(fi) * 5 / 4;
         if (rowh * 11 > usable) { fi = F_TINY; rowh = text_h(fi) * 5 / 4; }
         nvis = usable / rowh; if (nvis > nrows) nvis = nrows;
         if (sel < top) top = sel;
         if (sel >= top + nvis) top = sel - nvis + 1;
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 170);
         panel(px, py, pw, ph, 0x0c1226, 245);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_BIG, "GPIO location setup", W / 2, py + text_h(F_BIG) / 3, 0xf6c445, 255, 1, 1);
         if (changed) text_draw(F_TINY, "changes not saved", px + pw - W / 40, py + text_h(F_BIG) / 2, 0xf0b429, 255, 2, 0);
         /* the list */
         for (i = top; i < top + nvis; i++) {
            char l[64], r[64];
            int ry = ytop + (i - top) * rowh, f = i - 1, tx = ry + (rowh - text_h(fi)) / 2;
            int pinx = listx + listw * 66 / 100, keyx = listx + listw - W / 80;
            Uint32 c = (i >= 1 && i <= NGF) ? gcol(gfn[f].grp) : 0xf6c445;
            if (i == sel) {
               SDL_Rect rr = { listx, ry, listw, rowh };
               SDL_SetTextureColorMod(bar_tex, 0x3a, 0x5b, 0xd8);
               SDL_SetTextureAlphaMod(bar_tex, picking ? 120 : 220);
               SDL_RenderCopy(ren, bar_tex, NULL, &rr);
               fill(listx, ry, W / 220 + 2, rowh, 0xf6c445, 255);
            }
            if (i == 0) {
               text_draw(fi, "Shift key", listx + W / 60, tx, i == sel ? 0xffffff : 0xf6c445, 255, 0, 0);
               snprintf(r, sizeof r, "%s", g_shift >= 0 ? gfn[g_shift].name : "none");
               text_draw(fi, r, keyx, tx, g_shift >= 0 ? 0xe6edf3 : 0x6f7a98, 255, 2, 0);
            } else if (i <= NGF) {
               int shown = i == sel && col == 1;
               fill(listx + W / 60, ry + rowh / 4, rowh / 2, rowh / 2, c, 255);
               text_draw(fi, gfn[f].name, listx + W / 60 + rowh, tx, i == sel ? 0xffffff : 0xb8c0d8, 255, 0, 0);
               if (pin[f] >= 0) snprintf(r, sizeof r, "GPIO%d", pin[f]); else snprintf(r, sizeof r, "not used");
               text_draw(fi, r, pinx, tx, pin[f] >= 0 ? 0xe6edf3 : 0x6f7a98, 255, 2, 0);
               if (f == g_shift) { text_draw(fi, "shift key", keyx, tx, 0xf6c445, 255, 2, 0); }
               else if (g_sk[f] > 0) text_draw(fi, sk_label[g_sk[f] - 1], keyx, tx, 0xf6c445, 255, 2, 0);
               else text_draw(fi, g_shift >= 0 ? "same key" : "-", keyx, tx, 0x6f7a98, 255, 2, 0);
               if (i == sel && !picking) {
                  if (shown) frame_rect(pinx + W / 120, ry + 1, keyx + W / 160 - pinx - W / 120, rowh - 2, 0xf6c445, 255, 2);
                  else frame_rect(listx + W / 60 + rowh, ry + 1, pinx + W / 160 - (listx + W / 60 + rowh), rowh - 2, 0xf6c445, 160, 1);
               }
            } else {
               snprintf(l, sizeof l, "%s", i == NGF + 1 ? "Profiles..." : i == NGF + 2 ? "Input test" : i == NGF + 3 ? "Use the default locations" : "Save");
               text_draw(fi, l, listx + W / 60, tx, i == sel ? 0xffffff : 0xf6c445, 255, 0, 0);
            }
         }
         if (top > 0) text_draw(F_TINY, "^", listx + listw + W / 100, ytop, 0xf6c445, 220, 0, 0);
         if (top + nvis < nrows) text_draw(F_TINY, "v", listx + listw + W / 100, ytop + nvis * rowh - text_h(F_TINY), 0xf6c445, 220, 0, 0);
         /* the header: odd pins on the left, even on the right, pin 1 at the top left */
         pitch = usable / 21;
         {
            int sz = pitch * 6 / 10, cxl = hx + hw / 2 - pitch * 7 / 10 - sz / 2, cxr = hx + hw / 2 + pitch * 7 / 10 - sz / 2;
            int selpin = (!picking && sel >= 1 && sel <= NGF && pin[sel - 1] >= 0) ? bcm_pin(pin[sel - 1]) : 0;
            panel(cxl - pitch / 2 - W / 80, ytop - pitch / 2, cxr - cxl + sz + pitch + W / 40, pitch * 21, 0x161b22, 255);
            for (p = 1; p <= 40; p++) {
               int col = (p - 1) % 2, row = (p - 1) / 2, x = col ? cxr : cxl;
               Uint32 c; int used = -1, k;
               char lab[32];
               y = ytop + row * pitch + pitch / 8;
               for (k = 0; k < NGF; k++) if (pin[k] >= 0 && pinbcm[p] == pin[k]) used = k;
               switch (pin_kind(p)) {
               case PK_GND: c = 0x8a8f98; snprintf(lab, sizeof lab, "GND"); break;
               case PK_PWR: c = 0xff5a5a; snprintf(lab, sizeof lab, "%s", (p == 2 || p == 4) ? "5V" : "3V3"); break;
               case PK_ID:  c = 0xf0b429; snprintf(lab, sizeof lab, "ID"); break;
               case PK_AVOID: c = 0xf0b429; snprintf(lab, sizeof lab, "GPIO%d", pinbcm[p]); break;
               default: c = used >= 0 ? gcol(gfn[used].grp) : 0x4a4f58; snprintf(lab, sizeof lab, "%s", used >= 0 ? gfn[used].name : "");
                        if (used < 0) snprintf(lab, sizeof lab, "GPIO%d", pinbcm[p]);
               }
               if (p == 1) frame_rect(x - 2, y - 2, sz + 4, sz + 4, 0xffffff, 255, 1);
               panel(x, y, sz, sz, c, 255);
               text_draw(F_TINY, lab, col ? x + sz + W / 200 + 2 : x - W / 200 - 2, y + (sz - text_h(F_TINY)) / 2,
                         used >= 0 ? c : 0x8b949e, 255, col ? 0 : 2, 0);
               if (p == selpin) frame_rect(x - 4, y - 4, sz + 8, sz + 8, 0xffffff, 255, 2);
               if (picking && p == cp) frame_rect(x - 5, y - 5, sz + 10, sz + 10, 0xf6c445, 255, 3);
            }
         }
         /* the line under the list and the keys */
         {
            char fit[200];
            if (picking) {
               int k = pin_kind(cp), b = pinbcm[cp], u = -1, j;
               for (j = 0; j < NGF; j++) if (pin[j] >= 0 && pin[j] == b) u = j;
               if (k == PK_GND) snprintf(msg, sizeof msg, "Location %d is a ground location - not for a switch signal", cp);
               else if (k == PK_PWR) snprintf(msg, sizeof msg, "Location %d is power - never connect a switch signal here", cp);
               else if (k == PK_ID) snprintf(msg, sizeof msg, "Location %d is reserved for the Pi's ID chip", cp);
               else if (k == PK_AVOID) snprintf(msg, sizeof msg, "Location %d (GPIO%d) is best avoided: serial console or fixed pull-up", cp, b);
               else if (u >= 0 && u != sel - 1) snprintf(msg, sizeof msg, "Location %d (GPIO%d) is already %s", cp, b, gfn[u].name);
               else snprintf(msg, sizeof msg, "Location %d (GPIO%d) is free: B1 uses it for %s", cp, b, gfn[sel - 1].name);
            }
            if (*msg) { text_fit(F_TINY, msg, pw - W / 20, fit, sizeof fit); text_draw(F_TINY, fit, W / 2, ybot + text_h(F_TINY) / 8, 0xf6c445, 255, 1, 0); }
            text_fit(F_TINY, picking ? "Arrows: move on the header     B1: use this location     B2: cancel"
                                     : sel >= 1 && sel <= NGF ? (col ? "B1: shifted key     Left: back to the location     B2: back"
                                                              : "B1: location     Right: shifted key     Left: not used     B2: back")
                                              : "Up/Down: choose     B1: select     B2 / Esc: back",
                     pw - W / 20, fit, sizeof fit);
            text_draw(F_TINY, fit, W / 2, py + ph - text_h(F_TINY) * 3 / 2, 0x8890a8, 220, 1, 0);
         }
         end_frame();
         dirty = 0;
      }
      a = wait_action();
      if (!running) return;
      if (web_hot) {                      /* Shift+W: the hidden setup page on the network */
         web_hot = 0;
         remote_screen();
         gpio_load(pin); changed = 0; picking = 0; msg[0] = 0; dirty = 1;
         continue;
      }
      if (a == A_NONE) { SDL_Delay(15); continue; }
      dirty = 1;
      if (a == A_TAB) {                   /* Start three times quickly: same as Shift+W, for a pad with no keyboard */
         Uint32 now = SDL_GetTicks();
         tabs = (now - tab_t < 1500) ? tabs + 1 : 1; tab_t = now;
         if (tabs >= 3) { tabs = 0; web_hot = 1; }
         continue;
      }
      tabs = 0;
      if (picking) {
         int row = (cp - 1) / 2, col = (cp - 1) % 2;
         if (a == A_UP) row = (row + 19) % 20;
         else if (a == A_DOWN) row = (row + 1) % 20;
         else if (a == A_LEFT || a == A_RIGHT) col ^= 1;
         else if (a == A_OPT || a == A_BACK || a == A_MENU) { picking = 0; msg[0] = 0; continue; }
         else if (a == A_OK) {
            int k = pin_kind(cp), b = pinbcm[cp], u = -1, j;
            for (j = 0; j < NGF; j++) if (pin[j] == b) u = j;
            if (k != PK_OK) { snprintf(msg, sizeof msg, "That location can't be used for a switch - choose another"); continue; }
            if (u >= 0 && u != sel - 1) { snprintf(msg, sizeof msg, "Already used by %s - set that one to 'not used' first", gfn[u].name); continue; }
            pin[sel - 1] = b; changed = 1; picking = 0; msg[0] = 0;
            continue;
         }
         cp = row * 2 + col + 1;
         continue;
      }
      msg[0] = 0;
      if (a == A_UP) sel = (sel + nrows - 1) % nrows;
      else if (a == A_DOWN) sel = (sel + 1) % nrows;
      else if (a == A_RIGHT && sel >= 1 && sel <= NGF) col = 1;
      else if (a == A_LEFT && sel >= 1 && sel <= NGF) { if (col) col = 0; else if (pin[sel - 1] >= 0) { pin[sel - 1] = -1; changed = 1; } }
      else if (a == A_OK) {
         if (sel == 0) {                  /* which switch is the shift key */
            const char *items[NGF + 1];
            int r;
            items[0] = "None (no shift key)";
            for (i = 0; i < NGF; i++) items[i + 1] = gfn[i].name;
            menu_note = "Hold this switch and press another to send its shifted key. Alone, it sends its own key when let go.";
            r = menu("Shift key", items, NGF + 1, g_shift + 1);
            menu_note = NULL;
            if (r >= 0 && r - 1 != g_shift) { g_shift = r - 1; changed = 1; }
         }
         else if (sel <= NGF && col == 1) {      /* the shifted key for this switch */
            const char *items[NSK + 1];
            char t[64];
            int r;
            if (g_shift < 0) { snprintf(msg, sizeof msg, "Choose a shift key first (the top row)"); continue; }
            if (sel - 1 == g_shift) { snprintf(msg, sizeof msg, "%s is the shift key itself", gfn[g_shift].name); continue; }
            items[0] = "None (sends nothing while shifted)";
            for (i = 0; i < NSK; i++) items[i + 1] = sk_label[i];
            snprintf(t, sizeof t, "%s with %s held", gfn[sel - 1].name, gfn[g_shift].name);
            menu_note = "The key it sends while the shift switch is held";
            r = menu(t, items, NSK + 1, g_sk[sel - 1]);
            menu_note = NULL;
            if (r >= 0 && r != g_sk[sel - 1]) { g_sk[sel - 1] = r; changed = 1; }
         }
         else if (sel <= NGF) { picking = 1; cp = pin[sel - 1] >= 0 && bcm_pin(pin[sel - 1]) ? bcm_pin(pin[sel - 1]) : (sel < 10 ? 12 : 11); }
         else if (sel == NGF + 1) { if (profiles_screen(pin)) changed = 1; }
         else if (sel == NGF + 3) { for (i = 0; i < NGF; i++) { pin[i] = gdef[i]; g_sk[i] = 0; } g_shift = -1; changed = 1; say(0, "Default locations loaded - choose Save to keep them"); }
         else if (sel == NGF + 4) {
            if (gpio_save_confirmed(pin)) { changed = 0; say(0, gpio_enabled() ? "Saved - the GPIO controls restarted" : "Saved. Turn on System > Player controls: GPIO to use it"); }
            else dirty = 1;
         } else if (sel == NGF + 2) {
            if (!exists("vantage-gpio")) { say(1, "The GPIO program isn't installed - run install.sh again"); continue; }
            gpio_test_screen(pin);
            dirty = 1;
         }
      } else if (a == A_OPT || a == A_BACK || a == A_MENU) {
         if (changed) {
            static const char *sv[3] = { "Save and leave", "Leave without saving", "Keep editing" };
            int r = menu("Save the location changes?", sv, 3, 0);
            if (r == 0) { if (!gpio_save_confirmed(pin)) continue; return; }
            if (r == 1) return;
            continue;
         }
         return;
      }
   }
}

/* ---- 0.4.2: hide System menu items you don't use.  Left on an item (after a confirmation) hides it; hold Up and press B1
        for the list of every item, shown or hidden, to switch them back on.  Kept in menu-hidden.cfg, so a trimmed menu
        is the menu from then on. ---- */
#define HID_MAX 40
static char hid_list[HID_MAX][24];
static int hid_n, hid_loaded;
static void hid_load(void)
{
   FILE *f;
   char line[80];
   if (hid_loaded) return;
   hid_loaded = 1; hid_n = 0;
   if (!(f = fopen("menu-hidden.cfg", "r"))) return;
   while (fgets(line, sizeof line, f) && hid_n < HID_MAX) {
      char id[24];
      if (sscanf(line, " system.%23[a-z0-9]", id) == 1) snprintf(hid_list[hid_n++], 24, "%s", id);
   }
   fclose(f);
}
static int hid_is(const char *id) { int i; hid_load(); for (i = 0; i < hid_n; i++) if (!strcmp(hid_list[i], id)) return 1; return 0; }
static void hid_save(void)
{
   FILE *f = fopen("menu-hidden.cfg", "w");
   int i;
   if (!f) { say(1, "Couldn't save the menu choices (folder not writable?)"); return; }
   fputs("# System menu items hidden from the menu (System menu: Left hides one; hold Up + B1 to show them again)\n", f);
   for (i = 0; i < hid_n; i++) fprintf(f, "system.%s\n", hid_list[i]);
   fclose(f);
}
static void hid_set(const char *id, int hide)
{
   int i;
   hid_load();
   for (i = 0; i < hid_n; i++) if (!strcmp(hid_list[i], id)) { memmove(hid_list[i], hid_list[i + 1], (size_t)(hid_n - i - 1) * 24); hid_n--; break; }
   if (hide && hid_n < HID_MAX) snprintf(hid_list[hid_n++], 24, "%s", id);
   hid_save();
}
static void hid_confirm(const char *id, const char *name)
{
   static const char *yn[2] = { "Yes, hide it", "No, keep it" };
   char t[120];
   snprintf(t, sizeof t, "%s.  Show it again: hold Up + B1", name);
   menu_note = t;
   if (menu("Hide this menu item?", yn, 2, 1) == 0) { hid_set(id, 1); say(0, "Hidden. To show it again: hold Up and press B1 in the System menu"); }
   menu_note = NULL;
}
static void hid_manage(const char **ids, const char **names, int n)
{
   static char lab[32][96];
   const char *it[34];
   int sel = 0, i, r;
   for (;;) {
      it[0] = "Show all items again"; it[1] = "Back";
      for (i = 0; i < n && i < 32; i++) { snprintf(lab[i], sizeof lab[i], "%s   %s", i == 0 || !hid_is(ids[i]) ? "Shown " : "Hidden", names[i]); it[i + 2] = lab[i]; }
      menu_note = "B1 turns an item on or off. Your choices are kept.";
      r = menu("System menu items", it, n + 2, sel);
      menu_note = NULL;
      if (r < 0 || r == 1) return;
      sel = r;
      if (r == 0) { hid_n = 0; hid_save(); sel = 0; continue; }
      if (r == 2) { say(0, "Return to games always stays"); continue; }
      hid_set(ids[r - 2], !hid_is(ids[r - 2]));
   }
}

/* ---- 0.4.2: back up and restore your settings (vantage-backup.sh does the work, so install.sh uses the same code) ---- */
static int run_backup_script(const char *a1, const char *a2, const char *a3)
{
   pid_t pid = fork();
   int st = 0, t = 0;
   if (pid < 0) return -1;
   if (pid == 0) {
      int fd = open("/dev/null", O_WRONLY);
      if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); }
      execl("/bin/sh", "sh", "vantage-backup.sh", a1, a2, a3, (char *)NULL);
      _exit(127);
   }
   for (;;) {                       /* keep the screen alive while it works */
      SDL_Event e;
      pid_t r = waitpid(pid, &st, WNOHANG);
      if (r == pid) break;
      if (r < 0) return -1;
      while (SDL_PollEvent(&e)) if (e.type == SDL_QUIT) { running = 0; }
      if (t % 10 == 0) {
         int pw = W * 3 / 5, ph = H / 4, px = (W - pw) / 2, py = (H - ph) / 2;
         begin_frame();
         draw_main(cur_tab, cur_sel);
         fill(0, 0, W, H, 0x000000, 170);
         panel(px, py, pw, ph, 0x0c1226, 245);
         frame_rect(px, py, pw, ph, 0x3a5bd8, 200, 2);
         text_draw(F_MED, "Working...", W / 2, py + ph / 2, 0xf6c445, 255, 1, 1);
         end_frame();
      }
      t++;
      SDL_Delay(50);
   }
   return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static void result_box(const char *title, const char *fmt, ...)
{
   static const char *ok[1] = { "OK" };
   char m[260];
   va_list ap;
   va_start(ap, fmt); vsnprintf(m, sizeof m, fmt, ap); va_end(ap);
   menu_note = m;
   menu(title, ok, 1, 0);
   menu_note = NULL;
}

/* places a backup can go or come from: the backups folder, and any USB stick mounted under /media or /mnt */
static int backup_places(char dirs[][200], char names[][64], int max, int need_writable)
{
   static const char *pats[] = { "/media/*/*", "/media/*", "/mnt/*", NULL };
   int n = 0, i, k;
   snprintf(dirs[n], 200, "backups"); snprintf(names[n], 64, "This Pi (the backups folder)"); n++;
   for (k = 0; pats[k]; k++) {
      glob_t g;
      if (glob(pats[k], 0, NULL, &g) != 0) continue;
      for (i = 0; i < (int)g.gl_pathc && n < max; i++) {
         struct stat st, ps;
         char par[200];
         int dup = 0, j;
         if (stat(g.gl_pathv[i], &st) != 0 || !S_ISDIR(st.st_mode)) continue;
         snprintf(par, sizeof par, "%.*s", (int)(strrchr(g.gl_pathv[i], '/') - g.gl_pathv[i]), g.gl_pathv[i]);
         if (stat(par, &ps) != 0 || ps.st_dev == st.st_dev) continue;       /* only a mounted drive, not an ordinary folder */
         if (need_writable && access(g.gl_pathv[i], W_OK) != 0) continue;
         if (strlen(g.gl_pathv[i]) > 190) continue;
         for (j = 0; j < n; j++) if (!strcmp(dirs[j], g.gl_pathv[i])) dup = 1;
         if (dup) continue;
         snprintf(dirs[n], 200, "%s", g.gl_pathv[i]);
         snprintf(names[n], 64, "USB / drive: %s", strrchr(g.gl_pathv[i], '/') + 1);
         n++;
      }
      globfree(&g);
   }
   return n;
}

static void backup_menu(void)
{
   static char dirs[12][200], names[12][64];
   int sel = 0;
   for (;;) {
      static const char *items[4] = { "Back up settings", "Back up settings and ROMs", "Restore settings", "Back" };
      int r;
      menu_note = "Keymaps, GPIO profiles, pad setups, high scores, menu and emulator settings";
      r = menu("Back up / restore", items, 4, sel);
      menu_note = NULL;
      if (r < 0 || r == 3 || !running) return;
      sel = r;
      if (r == 0 || r == 1) {
         const char *pl[12];
         char file[300];
         int n = backup_places(dirs, names, 12, 1), k = 0, i, rc;
         time_t tt = time(NULL);
         struct tm *tmv = localtime(&tt);
         if (n > 1) {
            for (i = 0; i < n; i++) pl[i] = names[i];
            k = menu("Save the backup where?", pl, n, n > 1 ? 1 : 0);
            if (k < 0 || !running) continue;
         }
         mkdir(dirs[k], 0755);
         snprintf(file, sizeof file, "%s/vantage-backup-%04d%02d%02d-%02d%02d%s.tar.gz", dirs[k], tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
                  tmv->tm_hour, tmv->tm_min, r == 1 ? "-roms" : "");
         rc = run_backup_script("backup", file, r == 1 ? "--roms" : "");
         if (rc == 0) result_box("Backed up", "Saved as %s", file);
         else result_box("Backup failed", "Couldn't write %s (%s)", file, rc == 3 ? "nothing to back up yet" : "is the drive full or read-only?");
      } else {
         static char files[40][300], lab[40][110];
         const char *fl[40];
         int nf = 0, n = backup_places(dirs, names, 12, 0), i, k, rc;
         for (i = 0; i < n && nf < 40; i++) {
            glob_t g;
            char pat[260];
            snprintf(pat, sizeof pat, "%s/vantage-backup-*.tar.gz", dirs[i]);
            if (glob(pat, 0, NULL, &g) != 0) continue;
            for (k = (int)g.gl_pathc - 1; k >= 0 && nf < 40; k--) {     /* newest first within a place */
               snprintf(files[nf], 300, "%s", g.gl_pathv[k]);
               snprintf(lab[nf], 110, "%s: %s", i ? "USB" : "Pi", strrchr(g.gl_pathv[k], '/') + 15);
               fl[nf] = lab[nf]; nf++;
            }
            globfree(&g);
         }
         if (!nf) { result_box("Restore settings", "No backups found in the backups folder or on a USB drive"); continue; }
         menu_note = "Pick the backup to put back";
         k = menu("Restore which backup?", fl, nf, 0);
         menu_note = NULL;
         if (k < 0 || !running) continue;
         {
            static const char *yn[2] = { "Yes, restore it", "No, keep what I have" };
            char t[80];
            snprintf(t, sizeof t, "Restore %s?", strrchr(files[k], '/') + 1);
            menu_note = "Replaces your settings, keymaps and high scores with the ones in the backup. The current ones are saved first.";
            r = menu(t, yn, 2, 1);
            menu_note = NULL;
            if (r != 0) continue;
         }
         rc = run_backup_script("restore", files[k], "");
         if (rc == 0) {
            if (gpio_enabled()) sudo_ctl("restart", "vantage-gpio");
            result_box("Restored", "Done. Restart the menu (or reboot) to use the restored settings");
         } else result_box("Restore failed", "That file couldn't be restored - nothing was changed");
      }
   }
}

/* 0.4.6: Wi-Fi on/off and raspi-config from the System menu */
static const char *rfkill_prog(void)   /* /usr/sbin isn't in a normal user's PATH, so look in the usual places */
{
   static const char *p[] = { "/usr/sbin/rfkill", "/sbin/rfkill", "/usr/bin/rfkill" };
   unsigned i;
   for (i = 0; i < sizeof p / sizeof p[0]; i++) if (access(p[i], X_OK) == 0) return p[i];
   return NULL;
}

static int wifi_state(void)          /* 1 on, 0 off (blocked), -1 no Wi-Fi found; read from /sys, no program needed */
{
   glob_t g;
   size_t i;
   int found = 0, blocked = 0;
   if (glob("/sys/class/rfkill/rfkill*", 0, NULL, &g) != 0) return -1;
   for (i = 0; i < g.gl_pathc; i++) {
      char p[300], ty[32] = "";
      FILE *f;
      snprintf(p, sizeof p, "%s/type", g.gl_pathv[i]);
      if (!(f = fopen(p, "r"))) continue;
      if (!fgets(ty, sizeof ty, f)) ty[0] = 0;
      fclose(f);
      if (strncmp(ty, "wlan", 4) != 0) continue;
      found = 1;
      snprintf(p, sizeof p, "%s/soft", g.gl_pathv[i]);
      if ((f = fopen(p, "r"))) { int v = 0; if (fscanf(f, "%d", &v) == 1 && v) blocked = 1; fclose(f); }
      snprintf(p, sizeof p, "%s/hard", g.gl_pathv[i]);
      if ((f = fopen(p, "r"))) { int v = 0; if (fscanf(f, "%d", &v) == 1 && v) blocked = 1; fclose(f); }
   }
   globfree(&g);
   return found ? !blocked : -1;
}

static void wifi_toggle(void)
{
   static const char *yn[2] = { "No, leave Wi-Fi on", "Yes, turn Wi-Fi off" };
   int st = wifi_state();
   const char *rk = rfkill_prog();
   char c[160];
   if (st < 0) { say(1, "No Wi-Fi found on this Pi"); return; }
   if (!rk) { say(1, "The rfkill program is missing - install it with: sudo apt install rfkill"); return; }
   if (st == 1) {
      menu_note = "Remote access, and screenshot downloads need Wi-Fi. A network cable keeps working.";
      if (menu("Turn Wi-Fi off?", yn, 2, 0) != 1) { menu_note = NULL; return; }
      menu_note = NULL;
      mlog("Wi-Fi turned off from the System menu");
      if ((snprintf(c, sizeof c, "sudo -n %s block wifi >/dev/null 2>&1", rk), system(c)) != 0) { say(1, "Couldn't turn Wi-Fi off - run install.sh again to allow it"); return; }
   } else {
      mlog("Wi-Fi turned on from the System menu");
      if ((snprintf(c, sizeof c, "sudo -n %s unblock wifi >/dev/null 2>&1", rk), system(c)) != 0) { say(1, "Couldn't turn Wi-Fi on - run install.sh again to allow it"); return; }
   }
   SDL_Delay(500);
   say(0, wifi_state() == 1 ? "Wi-Fi is on (it can take a few seconds to reconnect)" : "Wi-Fi is off");
}

/* 0.4.6: raspi-config on a pseudo terminal, so the pad can drive it.
   Keys on the real keyboard go straight through; the pad (via the menu's own
   button handling) sends Up / Down / Left / Right, Enter, Esc and Tab. */
extern int posix_openpt(int);   /* declared here: the build's feature macros hide them */
extern int grantpt(int);
extern int unlockpt(int);
extern char *ptsname(int);

static int raspi_bridge(void)
{
   int master, tfd = -1, status = 0, done = 0, restore = 0;
   struct termios saved, raw;
   struct winsize ws;
   pid_t pid;
   char *sl;
   if ((master = posix_openpt(O_RDWR | O_NOCTTY)) < 0) return -1;
   if (grantpt(master) < 0 || unlockpt(master) < 0 || !(sl = ptsname(master))) { close(master); return -1; }
   tfd = open("/dev/tty", O_RDWR | O_NOCTTY);
   if (tfd < 0) tfd = open("/dev/tty1", O_RDWR | O_NOCTTY);
   if (tfd < 0) { close(master); return -1; }
   if (ioctl(tfd, TIOCGWINSZ, &ws) == 0 && ws.ws_row) ioctl(master, TIOCSWINSZ, &ws);
   pid = fork();
   if (pid < 0) { close(master); close(tfd); return -1; }
   if (pid == 0) {
      int sfd;
      setsid();
      sfd = open(sl, O_RDWR);
      if (sfd < 0) _exit(126);
      ioctl(sfd, TIOCSCTTY, 0);
      dup2(sfd, 0); dup2(sfd, 1); dup2(sfd, 2);
      if (sfd > 2) close(sfd);
      close(master); close(tfd);
      execl("/bin/sh", "sh", "-c", "sudo -n raspi-config", (char *)NULL);
      _exit(127);
   }
   if (tcgetattr(tfd, &saved) == 0) { raw = saved; cfmakeraw(&raw); tcsetattr(tfd, TCSANOW, &raw); restore = 1; }
   if (SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) < 0) mlog("raspi-config: no pad input (%s)", SDL_GetError());
   else SDL_JoystickEventState(SDL_ENABLE);
   njoys = 0;
   while (!done) {
      struct pollfd pf[2];
      char buf[512];
      int a;
      pf[0].fd = tfd; pf[0].events = POLLIN;
      pf[1].fd = master; pf[1].events = POLLIN;
      if (poll(pf, 2, 25) > 0) {
         if (pf[0].revents & POLLIN) { ssize_t n = read(tfd, buf, sizeof buf); if (n > 0 && write(master, buf, (size_t)n) < 0) {} }
         if (pf[1].revents & POLLIN) {
            ssize_t n = read(master, buf, sizeof buf), w = 0;
            if (n > 0) { while (w < n) { ssize_t k = write(tfd, buf + w, (size_t)(n - w)); if (k <= 0) break; w += k; } }
            else if (n <= 0) done = 1;
         } else if (pf[1].revents & (POLLHUP | POLLERR)) done = 1;
      }
      if (SDL_WasInit(SDL_INIT_JOYSTICK)) {
         cap_pending = 0; cap_undo = 0;
         a = wait_action();
         cap_pending = 0; cap_undo = 0;
         {
            const char *k = a == A_UP ? "\033[A" : a == A_DOWN ? "\033[B" : a == A_RIGHT ? "\033[C" : a == A_LEFT ? "\033[D" :
                            a == A_OK ? "\r" : (a == A_OPT || a == A_BACK) ? "\033" : a == A_TAB ? "\t" : NULL;
            if (k && write(master, k, strlen(k)) < 0) {}
         }
      }
      if (quit_sig) kill(pid, SIGTERM);
      if (waitpid(pid, &status, WNOHANG) == pid) { pid = 0; done = 1; }
   }
   if (pid > 0) { kill(pid, SIGHUP); while (waitpid(pid, &status, 0) < 0 && errno == EINTR) ; }
   {  /* what raspi-config wrote just before it ended still goes to the screen */
      char buf[512];
      ssize_t n;
      fcntl(master, F_SETFL, fcntl(master, F_GETFL) | O_NONBLOCK);
      while ((n = read(master, buf, sizeof buf)) > 0) if (write(tfd, buf, (size_t)n) < 0) break;
   }
   {  int i; for (i = 0; i < njoys; i++) SDL_JoystickClose(joys[i]); njoys = 0; }
   SDL_Quit();
   if (restore) { tcflush(tfd, TCIFLUSH); tcsetattr(tfd, TCSANOW, &saved); }
   close(master); close(tfd);
   return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

static void raspi_config_run(void)
{
   static const char *yn[2] = { "No, back to the menu", "Yes, open raspi-config" };
   int rc;
   if (access("/usr/bin/raspi-config", X_OK) != 0) { say(1, "raspi-config isn't installed on this system"); return; }
   menu_note = "Pad: Up/Down/Left/Right move, B1 = Enter, B2 or Coin = Esc, Start = Tab. Typing needs a keyboard.";
   if (menu("Open raspi-config?", yn, 2, 0) != 1) { menu_note = NULL; return; }
   menu_note = NULL;
   gen_qn = 0; gen_stop(); dl_stop();
   save_cfg();
   mlog("raspi-config opened from the System menu");
   video_close();
   con_show();                           /* the console is needed for the text menus */
   rc = raspi_bridge();
   if (rc != 0) mlog("raspi-config ended with code %d (is it allowed in sudoers? run install.sh again)", rc);
   if (set_hidelaunch) con_hide();
   if (con_hidden && con_saved_ok) tcflush(con_fd, TCIFLUSH);
   if (!video_open()) {
      char why[sizeof exit_why];
      snprintf(why, sizeof why, "%s", exit_why);
      exit_why[0] = 0;
      set_exit_why(1, "couldn't get the screen back after raspi-config - %s", why);
      exit(1);
   }
   hk_down = 0;
}

/* ---- 0.4.6.10: USB sticks.  A stick that is still mounted when it is pulled gets a "not properly unmounted" warning
        (and can lose data), and nothing mounts one for you on the console, so the usual case is a stick mounted by hand
        before the menu starts.  At start, and from System > Eject USB stick, every USB stick mounted under /media, /mnt or
        /run/media is synced and unmounted, and the menu says when it is safe to unplug.  A stick holding files the menu
        itself uses (the ROM folder, this folder, ...) is left alone, and a busy one is never force-unmounted. ---- */
#define USB_MAX 8
typedef struct { char dev[64], mnt[300]; int inuse; } UsbMount;

static void mnt_unescape(char *s)              /* /proc/mounts writes a space as \040 */
{
   char *r = s, *w = s;
   while (*r) {
      if (r[0] == '\\' && r[1] >= '0' && r[1] <= '7' && r[2] >= '0' && r[2] <= '7' && r[3] >= '0' && r[3] <= '7') {
         *w++ = (char)((r[1] - '0') * 64 + (r[2] - '0') * 8 + (r[3] - '0')); r += 4;
      } else *w++ = *r++;
   }
   *w = 0;
}

static int dev_is_usb(const char *dev)
{
   char p[200], rp[PATH_MAX];
   const char *base = strrchr(dev, '/');
   if (getenv("VANTAGE_MOUNTS_FILE")) return !strncmp(dev, "/dev/sd", 7);       /* test hook */
   if (!base || strncmp(dev, "/dev/", 5)) return 0;
   snprintf(p, sizeof p, "/sys/class/block/%s", base + 1);
   if (!realpath(p, rp)) return 0;
   return strstr(rp, "/usb") != NULL;           /* its place in the device tree is below a USB port */
}

static int path_under(const char *path, const char *mnt)
{
   size_t l = strlen(mnt);
   return !strncmp(path, mnt, l) && (path[l] == '/' || path[l] == 0);
}

static int usb_in_use(const char *mnt)         /* does the menu keep its own files on this mount? */
{
   static const char *dirs[] = { ".", "roms", "sounds", "snaps", "capture", "hi", "logs", "backups", "snapshot", "dips", "precalc",
                                 "keys", "io", "nvram", "sta", NULL };
   char rp[PATH_MAX], v[300];
   int i;
   for (i = 0; dirs[i]; i++) if (realpath(dirs[i], rp) && path_under(rp, mnt)) return 1;
   if (vcfg_get("rompath", v, sizeof v) && realpath(v, rp) && path_under(rp, mnt)) return 1;
   if (vcfg_get("samples", v, sizeof v) && realpath(v, rp) && path_under(rp, mnt)) return 1;
   { ssize_t n = readlink("/proc/self/exe", rp, sizeof rp - 1); if (n > 0) { rp[n] = 0; if (path_under(rp, mnt)) return 1; } }
   return 0;
}

static int usb_list(UsbMount *o, int max)
{
   const char *mf = getenv("VANTAGE_MOUNTS_FILE");
   FILE *f = fopen(mf ? mf : "/proc/self/mounts", "r");
   char line[800];
   int n = 0;
   if (!f) return 0;
   while (n < max && fgets(line, sizeof line, f)) {
      char dev[64], mnt[300];
      if (sscanf(line, "%63s %299s", dev, mnt) != 2) continue;
      mnt_unescape(mnt);
      if (strncmp(mnt, "/media/", 7) && strncmp(mnt, "/mnt/", 5) && strncmp(mnt, "/run/media/", 11)) continue;   /* never the system's own */
      if (!dev_is_usb(dev)) continue;
      snprintf(o[n].dev, sizeof o[n].dev, "%s", dev);
      snprintf(o[n].mnt, sizeof o[n].mnt, "%s", mnt);
      o[n].inuse = usb_in_use(mnt);
      n++;
   }
   fclose(f);
   return n;
}

/* unmount one mount point; returns umount's exit code (0 = done), err gets what it said */
static int usb_umount_one(const char *mnt, char *err, size_t en)
{
   static const char *cands[] = { "/usr/bin/umount", "/bin/umount", "/usr/sbin/umount", "/sbin/umount", NULL };
   const char *up = "/usr/bin/umount", *tst = getenv("VANTAGE_UMOUNT_CMD");
   int pfd[2], st = 0, i;
   pid_t pid;
   size_t got = 0;
   err[0] = 0;
   for (i = 0; cands[i]; i++) if (access(cands[i], X_OK) == 0) { up = cands[i]; break; }
   if (pipe(pfd) < 0) return -1;
   pid = fork();
   if (pid < 0) { close(pfd[0]); close(pfd[1]); return -1; }
   if (pid == 0) {
      dup2(pfd[1], 1); dup2(pfd[1], 2);
      close(pfd[0]); close(pfd[1]);
      if (tst) execl(tst, tst, mnt, (char *)NULL);
      else if (geteuid() == 0) execl(up, up, mnt, (char *)NULL);
      else execl("/usr/bin/sudo", "sudo", "-n", up, mnt, (char *)NULL);
      _exit(127);
   }
   close(pfd[1]);
   for (;;) {
      char b[200];
      ssize_t r = read(pfd[0], b, sizeof b);
      if (r <= 0) break;
      if (got + (size_t)r < en) { memcpy(err + got, b, (size_t)r); got += (size_t)r; }
   }
   err[got < en ? got : en - 1] = 0;
   for (i = 0; err[i]; i++) if (err[i] == '\n') err[i] = ' ';
   close(pfd[0]);
   while (waitpid(pid, &st, 0) < 0 && errno == EINTR) ;
   return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* sync and unmount every USB stick; returns how many were mounted; msg is a sentence for the screen, *bad is set
   when a stick is still mounted and must not be pulled */
static int usb_eject_all(char *msg, size_t mn, int *bad)
{
   UsbMount m[USB_MAX];
   int n = usb_list(m, USB_MAX), i, ok = 0, left = 0, used = 0;
   *bad = 0; msg[0] = 0;
   if (!n) { snprintf(msg, mn, "No USB stick is mounted"); return 0; }
   sync();
   for (i = 0; i < n; i++) {
      char err[240];
      int rc;
      if (m[i].inuse) { used++; mlog("USB %s (%s): left mounted, the menu uses files on it", m[i].dev, m[i].mnt); continue; }
      rc = usb_umount_one(m[i].mnt, err, sizeof err);
      if (rc == 0) { ok++; mlog("USB %s (%s): unmounted, safe to unplug", m[i].dev, m[i].mnt); }
      else { left++; mlog("USB %s (%s): NOT unmounted (exit %d: %s)", m[i].dev, m[i].mnt, rc, err[0] ? err : "no message"); }
   }
   if (left) { *bad = 1; snprintf(msg, mn, "Couldn't unmount the USB stick - don't unplug it yet (see logs/vantage-menu.log)"); }
   else if (used && ok) { *bad = 1; snprintf(msg, mn, "USB stick unmounted, but another holds files the menu uses - leave that one plugged in"); }
   else if (used) { *bad = 1; snprintf(msg, mn, "This USB stick holds files the menu uses - leave it plugged in"); }
   else snprintf(msg, mn, ok > 1 ? "USB sticks unmounted - safe to unplug" : "USB stick unmounted - safe to unplug");
   return n;
}

static void system_menu(void)
{
   static const char *modes[4] = { "off", "make from the game", "download", "download, else make" };
   static const char *styles[4] = { "slideshow of screenshots", "dim the menu", "blank screen", "display off (sleep)" };
   static const int mins[] = { 0, 1, 2, 5, 10, 15, 30, 60 };
   char sy[48], rot[48], ej[80], pp[80], ms[64], as[80], dl[64], mk[64], sa[80], sv[64], ss[64], hl[64], at[80], t[48], pc[64], wf[48];
   const char *items[28];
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
      snprintf(ss, sizeof ss, "Screensaver style: %s", styles[set_saverstyle % 4]);
      snprintf(hl, sizeof hl, "Hide launch screen: %s", set_hidelaunch ? "on" : "off");
      snprintf(ms, sizeof ms, "Menu sounds: %s", set_menusound ? "on (soft click, faint pew)" : "off");
      snprintf(sy, sizeof sy, "System volume: %d of %d%s", set_sysvol, SYSVOL_MAX, set_sysvol == 0 ? " (mute)" : set_sysvol == SYSVOL_MAX ? " (one louder)" : "");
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
      items[12] = ms;
      items[13] = sy;   /* 0.4.8 */
      items[14] = as;
      items[15] = dl;
      items[16] = mk;
      snprintf(pc, sizeof pc, "Player controls: %s", controls_name());
      items[17] = pc;
      items[18] = "Set up the GPIO locations";
      items[19] = "Remote access (files, GPIO)";   /* 0.4.5 */
      items[20] = "Back up / restore settings";   /* 0.4.2 */
      { UsbMount um_[USB_MAX]; int nu = usb_list(um_, USB_MAX);
        if (nu) snprintf(ej, sizeof ej, "Eject USB stick (%d mounted)", nu); else snprintf(ej, sizeof ej, "Eject USB stick (none mounted)"); }
      { int w = wifi_state(); snprintf(wf, sizeof wf, "Wi-Fi: %s", w < 0 ? "not available" : w ? "on" : "off"); }
      items[21] = ej;
      items[22] = wf;   /* 0.4.6 */
      items[23] = "Raspberry Pi settings (raspi-config)";   /* 0.4.6 */
      items[24] = "Kiosk mode: off";   /* 0.2 */
      items[25] = "Exit to Linux";
      items[26] = "Reboot";
      items[27] = "Shut down";
      {
         static const char *sid[28] = { "return", "joy", "joyreset", "shift", "emu", "rot", "pixel", "scan", "attract", "saver", "saverstyle",
                                        "hidelaunch", "menusound", "sysvol", "autosnaps", "dlsnaps", "mksnaps", "controls", "gpiosetup", "remote", "backup", "usbeject", "wifi", "raspiconfig", "kiosk", "exit", "reboot", "shutdown" };
         static const char *snm[28] = { "Return to games (always shown)", "Configure joystick", "Reset joystick settings", "SHIFT functions",
                                        "Emulator settings (vantage.cfg)", "Monitor rotation", "Pixel-perfect scaling", "Scanlines, all games",
                                        "Attract sound, all games", "Screensaver", "Screensaver style", "Hide launch screen", "Menu sounds", "System volume", "Auto screenshots",
                                        "Download screenshots for all games", "Make screenshots for all games", "Player controls (USB or GPIO)",
                                        "Set up the GPIO locations", "Remote access", "Back up / restore settings", "Eject USB stick", "Wi-Fi on / off", "Raspberry Pi settings (raspi-config)", "Kiosk mode", "Exit to Linux", "Reboot", "Shut down" };
         const char *vi[28];
         int vis[28], nv = 0, k, pos = 0, r, nh = 0;
         char hint[120];
         for (k = 0; k < 28; k++) { if (k == 0 || !hid_is(sid[k])) { if (k == sel) pos = nv; vis[nv] = k; vi[nv++] = items[k]; } else nh++; }
         if (nh) snprintf(hint, sizeof hint, "Left: hide     B1: select     Up + B1: show %d hidden     B2: back", nh);
         else snprintf(hint, sizeof hint, "Left: hide an item     B1: select     B2 / Esc: back");
         menu_note = ADB_CREDIT; menu_hint = hint; menu_lr = 1; menu_chord = 1;
         r = menu("System", vi, nv, pos);
         menu_note = NULL; menu_hint = NULL; menu_lr = 0; menu_chord = 0;
         if (r == -2) { hid_manage(sid, snm, 28); continue; }
         if (r < 0) return;
         sel = vis[r];
         if (menu_dir) {                  /* Left hides (after asking); Right does nothing here */
            if (menu_dir < 0) { if (sel == 0) say(0, "Return to games always stays in the menu"); else hid_confirm(sid[sel], snm[sel]); }
            continue;
         }
      }
      if (sel <= 0) return;
      if (sel == 1) { joystick_setup(); continue; }
      if (sel == 2) {                 /* r26: back to the default buttons; 0.4.2: and a clean start for another pad */
         static const char *yn[2] = { "No, keep them", "Yes, start fresh with the default buttons" };
         if (!joy_has_settings()) { say(0, "No joystick settings saved - the default buttons are in use"); continue; }
         menu_note = "Clears the button setup and any per-game pad setups; the old files are kept as .old";
         if (menu("Reset joystick / gamepad settings?", yn, 2, 0) == 1) {
            if (joy_reset_all()) {
               char m[200];
               PadRoles pr = defroles;
               if (njoys) padroles(joys[0], &pr);
               jcfg_load();
               joy_target = 0; joy_pending = 1;   /* the pad is offered again as soon as this menu is left */
               snprintf(m, sizeof m, "Joystick reset: button 0 selects, 1 is options, SELECT %d + START %d open the System menu", pr.back, pr.start);
               say(0, m);
            } else
               say(1, "Couldn't remove the joystick settings (folder not writable?)");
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
      if (sel == 10) { set_saverstyle = (set_saverstyle + 1) % 4; save_cfg(); }
      if (sel == 11) {
         set_hidelaunch ^= 1; save_cfg();
         if (set_hidelaunch) con_hide(); else con_show();
      }
      if (sel == 12) { set_menusound ^= 1; save_cfg(); if (set_menusound) audio_open(); else audio_close(); }   /* 0.4.6.8 */
      if (sel == 13) {                                                    /* 0.4.8: B1 steps the volume up, 11 wraps to 0 */
         set_sysvol = set_sysvol >= SYSVOL_MAX ? 0 : set_sysvol + 1;
         save_cfg();
         snd_last = 0; snd_click();                                       /* a click at the new level, so it can be judged by ear */
         continue;
      }
      if (sel == 14) { set_autosnaps = (set_autosnaps + 1) & 3; save_cfg(); }
      if (sel == 15) {
         if (dl_busy()) dl_stop();
         else { dl_queue_all(1); dl_poll(); }
         return;
      }
      if (sel == 16) {
         if (gen_busy() || gen_qn) { gen_qn = 0; gen_stop(); gen_total = gen_done = 0; }
         else { gen_queue_all(); gen_poll(); }
         return;
      }
      if (sel == 17) { controls_cycle(); continue; }
      if (sel == 18) { gpio_screen(); continue; }
      if (sel == 19) { remote_screen(); continue; }
      if (sel == 20) { backup_menu(); continue; }
      if (sel == 21) { char um[240]; int bad = 0; usb_eject_all(um, sizeof um, &bad); say(bad, "%s", um); continue; }   /* 0.4.6.10 */
      if (sel == 22) { wifi_toggle(); continue; }
      if (sel == 23) { raspi_config_run(); continue; }
      if (sel == 24) { kiosk_lock(); if (set_kiosk) return; continue; }
      if (sel == 25) { set_exit_why(0, "Exit to Linux chosen in the System menu"); running = 0; return; }
      if (sel == 26 || sel == 27) {
         gen_qn = 0; gen_stop(); dl_stop();
         save_cfg();
         video_close();
         mlog("%s chosen in the System menu", sel == 26 ? "Reboot" : "Shut down");
         if (system(sel == 26 ? "sudo -n /sbin/reboot" : "sudo -n /sbin/poweroff") != 0 &&
             system(sel == 26 ? "systemctl reboot" : "systemctl poweroff") != 0) { }
         exit(0);
      }
   }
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
      for (k = 0; k < njoys; k++) {
         PadRoles pr;
         padroles(joys[k], &pr);
         char guid[40];
         SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joys[k]), guid, sizeof guid);
         mlog("  %d: %s, %d buttons (default SELECT %d, START %d, GUIDE %d), GUID %s", k, SDL_JoystickName(joys[k]) ? SDL_JoystickName(joys[k]) : "?",
              SDL_JoystickNumButtons(joys[k]), pr.back, pr.start, pr.guide, guid);
      }
      if (njoys) padroles(joys[0], &defroles);
      mlog("hide launch screen %s, menu memory %ld kB", set_hidelaunch ? "on" : "off", mem_kb());
   }
   diag_start();                        /* 0.4.6.7: system-info.txt, journal.txt, kernel.txt */
   if (!getenv("VANTAGE_NO_USB_UNMOUNT")) {   /* 0.4.6.10: a stick left mounted is made safe to pull */
      char um[240];
      int bad = 0;
      if (usb_eject_all(um, sizeof um, &bad) > 0) say(bad, "%s", um);
   }
   gpio_clear_override();               /* 0.4.2: leftovers of a crashed game or input test */
   unlink("gpio-testmode");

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
   cur_tab = tab; cur_sel = sel;
   joy_pads_check();
   last_tick = SDL_GetTicks();
   while (running) {
      int rows, a;
      Uint32 now;
      double dt;
      if (sel >= nlist) sel = nlist ? nlist - 1 : 0;
      rows = 8;
      cur_tab = tab; cur_sel = sel;
      if (joy_pending) joy_pads_check();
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
      { int os_ = sel, ot_ = tab;   /* 0.4.6.8: a soft click when the list moves */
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
            idle_since = last_tick = SDL_GetTicks();
            build_list(tab);                 /* r33: a renamed game moves to its new place */
            for (k = 0; k < nlist; k++) if (list[k] == gi) { sel = k; break; }
         }
         break;
      case A_MENU:
         if (running) mlog("System menu opened; the last input was: %s", last_in);
         if (running) system_menu();
         idle_since = last_tick = SDL_GetTicks();   /* 0.4.6.9: the time spent in the menus isn't idle time (no instant sleep afterwards) */
         if (list_stale) { list_stale = 0; build_list(tab); if (sel >= nlist) sel = nlist ? nlist - 1 : 0; }   /* 0.2: ROM folder changed */
         break;
      default:
         if (!dirty) SDL_Delay(15);
         break;
      }
      if ((a == A_UP || a == A_DOWN || a == A_LEFT || a == A_RIGHT || a == A_TAB || a == A_BACK) && (sel != os_ || tab != ot_)) snd_click();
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
