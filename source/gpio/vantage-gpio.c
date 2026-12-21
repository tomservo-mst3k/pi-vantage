/* vantage-gpio: joystick and buttons wired straight to the Raspberry Pi's GPIO locations.
 *
 * The switches (to ground) are read through the kernel's GPIO character device and
 * sent on as the same keys an arcade keyboard encoder such as the PiCoder sends, by
 * a virtual keyboard (uinput).  The menu and the emulator see an ordinary keyboard,
 * so a stick wired to the pins behaves exactly like one on an encoder: the same
 * keys, the same B1 + Down held for 3 seconds to leave a game, nothing else to set up.
 *
 *    vantage-gpio [-c gpio.cfg]    run (as root, normally from vantage-gpio.service)
 *    vantage-gpio -test            show each pin as it is pressed, to check the wiring
 *    vantage-gpio -pullline        print the config.txt line that turns the pull-ups on
 *    vantage-gpio -check           read the config and say what it found
 *
 * 0.4.2: a SHIFT switch.  gpio.cfg may name any switch as the shift key (shift=p1_start) and give other switches a
 * shifted key (shift_p1_coin=esc).  Holding the shift switch and pressing such a switch sends the shifted key instead;
 * a shift switch pressed and released on its own still sends its own key (as a tap, when it is let go).  The file is
 * read again whenever it changes, and so is gpio-override (next to it), which the menu uses to give one game its own
 * profile: if that file exists, the pins and shift lines of the profile it names replace the ones in gpio.cfg.
 *
 * Needs only the Linux kernel headers: no libgpiod, so it builds the same on Buster to Trixie.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/gpio.h>
#include <linux/input.h>
#include <linux/uinput.h>

#ifndef GPIOHANDLE_REQUEST_BIAS_PULL_UP
#define GPIOHANDLE_REQUEST_BIAS_PULL_UP (1UL << 5)    /* kernel 5.5 and later */
#endif

#define MAXPINS 40
#define POLL_MS 3

static const struct { const char *name; int key; } keytab[] = {
   { "p1_up", KEY_UP },     { "p1_down", KEY_DOWN },   { "p1_left", KEY_LEFT },  { "p1_right", KEY_RIGHT },
   { "p1_b1", KEY_LEFTCTRL }, { "p1_b2", KEY_LEFTALT }, { "p1_b3", KEY_SPACE },
   { "p1_start", KEY_1 },   { "p1_coin", KEY_5 },
   { "p2_up", KEY_R },      { "p2_down", KEY_F },      { "p2_left", KEY_D },     { "p2_right", KEY_G },
   { "p2_b1", KEY_A },      { "p2_b2", KEY_S },        { "p2_b3", KEY_Q },
   { "p2_start", KEY_2 },   { "p2_coin", KEY_6 },
   { "esc", KEY_ESC },      { "enter", KEY_ENTER },    { "tab", KEY_TAB },       { "pause", KEY_P },   { "reset", KEY_F3 },
};
#define NKEYS (int)(sizeof keytab / sizeof keytab[0])

/* the keys a shifted switch can send (the menu and the setup page offer the same list, in the same order) */
static const struct { const char *name; int key; } skeys[] = {
   { "esc", KEY_ESC }, { "enter", KEY_ENTER }, { "tab", KEY_TAB }, { "pause", KEY_P }, { "reset", KEY_F3 },
   { "f1", KEY_F1 }, { "f2", KEY_F2 }, { "f4", KEY_F4 }, { "f5", KEY_F5 }, { "f6", KEY_F6 }, { "f7", KEY_F7 },
   { "f8", KEY_F8 }, { "f9", KEY_F9 }, { "f10", KEY_F10 }, { "f11", KEY_F11 }, { "f12", KEY_F12 },
   { "space", KEY_SPACE }, { "backspace", KEY_BACKSPACE },
   { "up", KEY_UP }, { "down", KEY_DOWN }, { "left", KEY_LEFT }, { "right", KEY_RIGHT },
   { "lctrl", KEY_LEFTCTRL }, { "lalt", KEY_LEFTALT },
   { "1", KEY_1 }, { "2", KEY_2 }, { "3", KEY_3 }, { "4", KEY_4 }, { "5", KEY_5 }, { "6", KEY_6 }, { "7", KEY_7 },
   { "8", KEY_8 }, { "9", KEY_9 }, { "0", KEY_0 }, { "y", KEY_Y }, { "n", KEY_N },
};
#define NSKEYS (int)(sizeof skeys / sizeof skeys[0])

static struct {
   int gpio, key, fn, skey;          /* fn: the function (index in keytab); skey: its shifted key, 0 for none */
   const char *name;
   int stable, state, sent;          /* sent: the key held down for this switch now (0 none) */
} pin[MAXPINS];
static int npins, shift_fn = -1;
static int shift_set[40];            /* shift_<function>=key, by function, read before the pins are laid out */
static char chip[80] = "/dev/gpiochip0";
static int enabled, active_low = 1, debounce_ms = 10, verbose;
static volatile sig_atomic_t stop;

static void on_signal(int s) { (void)s; stop = 1; }

static int fn_index(const char *name) { int i; for (i = 0; i < NKEYS; i++) if (!strcmp(name, keytab[i].name)) return i; return -1; }
static int skey_index(const char *name) { int i; for (i = 0; i < NSKEYS; i++) if (!strcmp(name, skeys[i].name)) return i; return -1; }

/* one file's lines.  mapping: take the pins and shift lines too (the override file has nothing else) */
static int read_cfg(const char *path, int mapping_only)
{
   FILE *f = fopen(path, "r");
   char line[200];
   if (!f) return 0;
   while (fgets(line, sizeof line, f)) {
      char key[40], val[100];
      char *p = line;
      int i, n;
      while (*p == ' ' || *p == '\t') p++;
      if (*p == '#' || *p == '\n' || *p == 0) continue;
      if (sscanf(p, " %39[A-Za-z0-9_] = %99[^\r\n#]", key, val) != 2) continue;
      for (n = (int)strlen(val); n > 0 && (val[n - 1] == ' ' || val[n - 1] == '\t'); n--) val[n - 1] = 0;
      if (!strcmp(key, "enabled")) { if (!mapping_only) enabled = !strcasecmp(val, "yes") || !strcmp(val, "1"); }
      else if (!strcmp(key, "chip")) { if (!mapping_only) snprintf(chip, sizeof chip, "%s", val); }
      else if (!strcmp(key, "active")) { if (!mapping_only) active_low = strcasecmp(val, "high") != 0; }
      else if (!strcmp(key, "debounce_ms")) { if (!mapping_only) debounce_ms = atoi(val) > 0 ? atoi(val) : 10; }
      else if (!strcmp(key, "shift")) {
         shift_fn = !strcasecmp(val, "none") ? -1 : fn_index(val);
         if (shift_fn < 0 && strcasecmp(val, "none")) fprintf(stderr, "vantage-gpio: shift=%s: not a switch name; ignored\n", val);
      }
      else if (!strncmp(key, "shift_", 6)) {
         int fi = fn_index(key + 6), ki = skey_index(val);
         if (fi < 0 || ki < 0) { fprintf(stderr, "vantage-gpio: %s=%s: not a known switch or key; ignored\n", key, val); continue; }
         shift_set[fi] = ki + 1;
      }
      else {
         for (i = 0; i < NKEYS; i++) if (!strcmp(key, keytab[i].name)) break;
         if (i == NKEYS) { fprintf(stderr, "vantage-gpio: unknown setting '%s' ignored\n", key); continue; }
         if (atoi(val) < 0 || atoi(val) > 63 || (atoi(val) == 0 && val[0] != '0')) {
            fprintf(stderr, "vantage-gpio: %s: '%s' is not a GPIO number\n", key, val); continue; }
         if (npins >= MAXPINS) { fprintf(stderr, "vantage-gpio: too many locations\n"); break; }
         {
            int k, dup = 0;
            for (k = 0; k < npins; k++) if (pin[k].gpio == atoi(val)) dup = 1;
            if (dup) { fprintf(stderr, "vantage-gpio: GPIO %s is used twice; %s ignored\n", val, key); continue; }
         }
         pin[npins].gpio = atoi(val); pin[npins].key = keytab[i].key; pin[npins].fn = i; pin[npins].name = keytab[i].name; npins++;
      }
   }
   fclose(f);
   return 1;
}

static char overpath[300];

/* the whole configuration: gpio.cfg, then the game's profile if gpio-override names one */
static int load_cfg(const char *path)
{
   FILE *o;
   int i;
   npins = 0; shift_fn = -1; memset(shift_set, 0, sizeof shift_set);
   if (!read_cfg(path, 0)) { fprintf(stderr, "vantage-gpio: can't read %s: %s\n", path, strerror(errno)); return 0; }
   if ((o = fopen(overpath, "r")) != NULL) {            /* the profile's mapping replaces the one in gpio.cfg */
      char name[120] = "", prof[400];
      if (fgets(name, sizeof name, o)) { name[strcspn(name, "\r\n")] = 0; }
      fclose(o);
      if (name[0] && !strchr(name, '/') && strstr(name, "..") == NULL) {
         const char *slash = strrchr(path, '/');
         int dl = slash ? (int)(slash - path) + 1 : 0;
         snprintf(prof, sizeof prof, "%.*sgpio-profiles/%s.cfg", dl, path, name);
         if (access(prof, R_OK) == 0) {
            npins = 0; shift_fn = -1; memset(shift_set, 0, sizeof shift_set);
            read_cfg(prof, 1);
            fprintf(stderr, "vantage-gpio: using profile %s\n", name);
         }
      }
   }
   for (i = 0; i < npins; i++) pin[i].skey = shift_set[pin[i].fn] ? skeys[shift_set[pin[i].fn] - 1].key : 0;
   return 1;
}

static int uinput_open(void)
{
   struct uinput_user_dev ud;
   int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK), k;
   if (fd < 0) fd = open("/dev/input/uinput", O_WRONLY | O_NONBLOCK);
   if (fd < 0) return -1;
   ioctl(fd, UI_SET_EVBIT, EV_KEY);
   ioctl(fd, UI_SET_EVBIT, EV_SYN);
   /* the whole keyboard, so that udev and SDL treat it as one */
   for (k = 1; k < 249; k++) ioctl(fd, UI_SET_KEYBIT, k);
   memset(&ud, 0, sizeof ud);
   snprintf(ud.name, UINPUT_MAX_NAME_SIZE, "vantage-gpio arcade keys");
   ud.id.bustype = BUS_VIRTUAL; ud.id.vendor = 0x1209; ud.id.product = 0x7a11; ud.id.version = 1;
   if (write(fd, &ud, sizeof ud) != sizeof ud || ioctl(fd, UI_DEV_CREATE) < 0) { close(fd); return -1; }
   return fd;
}

static void emit(int fd, int type, int code, int value)
{
   struct input_event ev;
   memset(&ev, 0, sizeof ev);
   ev.type = type; ev.code = code; ev.value = value;
   if (write(fd, &ev, sizeof ev) < 0) { /* the reader may be busy: the next change will get through */ }
}

static void pause_ms(int ms)
{
   struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
   nanosleep(&t, NULL);
}

static int hfd = -1, ufd = -1;
static struct gpiohandle_request req;

/* ask the kernel for the pins (all in one request; the pull-up when it can do it).  0 on failure */
static int open_lines(int quiet_pullmsg)
{
   int fd = open(chip, O_RDONLY), pulled = 1, i;
   if (fd < 0) { fprintf(stderr, "vantage-gpio: can't open %s: %s (run as root?)\n", chip, strerror(errno)); return 0; }
   memset(&req, 0, sizeof req);
   for (i = 0; i < npins; i++) req.lineoffsets[i] = pin[i].gpio;
   req.lines = npins;
   req.flags = GPIOHANDLE_REQUEST_INPUT | (active_low ? GPIOHANDLE_REQUEST_BIAS_PULL_UP : 0);
   snprintf(req.consumer_label, sizeof req.consumer_label, "vantage-gpio");
   if (ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &req) < 0) {
      pulled = 0;
      req.flags = GPIOHANDLE_REQUEST_INPUT;
      if (ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &req) < 0) {
         fprintf(stderr, "vantage-gpio: can't use those locations on %s: %s\n", chip, strerror(errno)); close(fd); return 0;
      }
   }
   close(fd);
   hfd = req.fd;
   if (!pulled && active_low && !quiet_pullmsg) {
      fprintf(stderr, "vantage-gpio: this kernel can't switch the pull-ups on itself; put this line in config.txt and reboot:\n   gpio=");
      for (i = 0; i < npins; i++) fprintf(stderr, "%s%d", i ? "," : "", pin[i].gpio);
      fprintf(stderr, "=ip,pu\n");
   }
   return 1;
}

static void tap(int fd, int key)
{
   emit(fd, EV_KEY, key, 1); emit(fd, EV_SYN, SYN_REPORT, 0);
   pause_ms(30);
   emit(fd, EV_KEY, key, 0); emit(fd, EV_SYN, SYN_REPORT, 0);
}

static void release_all(void)
{
   int i, any = 0;
   if (ufd < 0) return;
   for (i = 0; i < npins; i++) if (pin[i].sent) { emit(ufd, EV_KEY, pin[i].sent, 0); pin[i].sent = 0; any = 1; }
   if (any) emit(ufd, EV_SYN, SYN_REPORT, 0);
}

/* ---- input test (0.4.2).  While the menu's Input test screen is open it creates gpio-testmode next to gpio.cfg.  Then no keys are
   sent: every GPIO line of the header (BCM 2 to 27) is watched, and which ones are closed to ground is written to gpio-state
   ("vantage-gpio-state counter hexmask", the counter going up about every half second so the menu can tell the service is alive).
   The menu does the matching against the pins on screen, so a pin that isn't set up yet, or one with no function, shows too. ---- */
static char testpath[300], statepath[300];

static void raw_mode(void)
{
   int fd = open(chip, O_RDONLY), i, n = 0, fds[28];
   unsigned long counter = 0, last = 0xffffffffUL, mask;
   int since = 0;
   struct gpiohandle_data d;
   for (i = 0; i < 28; i++) fds[i] = -1;
   if (fd >= 0) {
      for (i = 2; i <= 27; i++) {
         struct gpiohandle_request r;
         memset(&r, 0, sizeof r);
         r.lineoffsets[0] = (unsigned)i; r.lines = 1;
         r.flags = GPIOHANDLE_REQUEST_INPUT | (active_low ? GPIOHANDLE_REQUEST_BIAS_PULL_UP : 0);
         snprintf(r.consumer_label, sizeof r.consumer_label, "vantage-gpio-test");
         if (ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &r) < 0) {
            r.flags = GPIOHANDLE_REQUEST_INPUT;
            if (ioctl(fd, GPIO_GET_LINEHANDLE_IOCTL, &r) < 0) continue;      /* in use by something else (serial console...): skipped */
         }
         fds[i] = r.fd; n++;
      }
      close(fd);
   } else fprintf(stderr, "vantage-gpio: can't open %s: %s\n", chip, strerror(errno));
   fprintf(stderr, "vantage-gpio: input test: watching %d lines\n", n);
   for (;;) {
      struct stat tst;
      if (stop || stat(testpath, &tst) != 0) break;
      if (time(NULL) - tst.st_mtime > 60) { unlink(testpath); break; }       /* the menu touches it while the test is open; a stale one is dropped */
      mask = 0;
      for (i = 2; i <= 27; i++) {
         if (fds[i] < 0) continue;
         memset(&d, 0, sizeof d);
         if (ioctl(fds[i], GPIOHANDLE_GET_LINE_VALUES_IOCTL, &d) < 0) continue;
         if (active_low ? !d.values[0] : d.values[0]) mask |= 1UL << i;
      }
      if (mask != last || ++since >= 500 / POLL_MS) {
         char tmp[320];
         FILE *f;
         snprintf(tmp, sizeof tmp, "%s.tmp", statepath);
         if ((f = fopen(tmp, "w")) != NULL) {
            fprintf(f, "vantage-gpio-state %lu %lx %d\n", ++counter, mask, n);
            fclose(f);
            chmod(tmp, 0644);
            rename(tmp, statepath);
         }
         last = mask; since = 0;
      }
      pause_ms(POLL_MS);
   }
   for (i = 2; i <= 27; i++) if (fds[i] >= 0) close(fds[i]);
   unlink(statepath);
}

static long stamp(const char *p) { struct stat st; return stat(p, &st) == 0 ? (long)st.st_mtime * 4 + (long)(st.st_size & 3) : -1; }

int main(int argc, char **argv)
{
   const char *cfg = "gpio.cfg";
   int i, test = 0, pullline = 0, check = 0, need;
   struct gpiohandle_data data;
   long st_cfg, st_ov;
   int ticks = 0;
   for (i = 1; i < argc; i++) {
      if (!strcmp(argv[i], "-c") && i + 1 < argc) cfg = argv[++i];
      else if (!strcmp(argv[i], "-test")) test = 1;
      else if (!strcmp(argv[i], "-pullline")) pullline = 1;
      else if (!strcmp(argv[i], "-check")) check = 1;
      else if (!strcmp(argv[i], "-v")) verbose = 1;
      else { fprintf(stderr, "usage: vantage-gpio [-c gpio.cfg] [-test | -pullline | -check] [-v]\n"); return 2; }
   }
   {  /* gpio-override sits next to the config */
      const char *slash = strrchr(cfg, '/');
      snprintf(overpath, sizeof overpath, "%.*sgpio-override", slash ? (int)(slash - cfg) + 1 : 0, cfg);
      snprintf(testpath, sizeof testpath, "%.*sgpio-testmode", slash ? (int)(slash - cfg) + 1 : 0, cfg);
      snprintf(statepath, sizeof statepath, "%.*sgpio-state", slash ? (int)(slash - cfg) + 1 : 0, cfg);
   }
   if (!load_cfg(cfg)) return 1;
   if (pullline) {
      if (!npins) { fprintf(stderr, "no locations in %s\n", cfg); return 1; }
      printf("gpio=");
      for (i = 0; i < npins; i++) printf("%s%d", i ? "," : "", pin[i].gpio);
      printf("=ip,%s\n", active_low ? "pu" : "pd");
      return 0;
   }
   if (check) {
      printf("%s: %s, chip %s, %s switches, %d ms debounce, %d locations\n", cfg, enabled ? "enabled" : "NOT enabled (enabled=yes to use it)",
             chip, active_low ? "to-ground" : "to-3.3V", debounce_ms, npins);
      printf("shift switch: %s\n", shift_fn >= 0 ? keytab[shift_fn].name : "none");
      for (i = 0; i < npins; i++) {
         printf("  GPIO%-2d  %s", pin[i].gpio, pin[i].name);
         if (pin[i].skey) printf("   shifted: %s", skeys[shift_set[pin[i].fn] - 1].name);
         printf("\n");
      }
      return 0;
   }
   signal(SIGINT, on_signal); signal(SIGTERM, on_signal);
   if (!test && access(testpath, F_OK) == 0) raw_mode();             /* the menu's Input test is open */
   if (!enabled && !test) { fprintf(stderr, "vantage-gpio: not enabled in %s (set enabled=yes); nothing to do\n", cfg); return 0; }
   if (!npins) { fprintf(stderr, "vantage-gpio: no locations set in %s\n", cfg); return 1; }
   if (!open_lines(0)) return 1;
   need = (debounce_ms + POLL_MS - 1) / POLL_MS;
   if (need < 1) need = 1;
   for (i = 0; i < npins; i++) { pin[i].stable = 0; pin[i].state = 0; pin[i].sent = 0; }
   if (!test) {
      ufd = uinput_open();
      if (ufd < 0) { fprintf(stderr, "vantage-gpio: can't create the virtual keyboard (/dev/uinput: %s). Try: sudo modprobe uinput\n", strerror(errno)); return 1; }
   }
   signal(SIGINT, on_signal); signal(SIGTERM, on_signal);
   fprintf(stderr, "vantage-gpio: %d locations on %s%s\n", npins, chip, test ? " (test: Ctrl-C to stop)" : "");
   st_cfg = stamp(cfg); st_ov = stamp(overpath);
   {
      int shift_held = 0, shift_used = 0, shift_pin = -1;
      for (i = 0; i < npins; i++) if (pin[i].fn == shift_fn) shift_pin = i;
      while (!stop) {
         int changed = 0, force = 0;
         if (++ticks >= 300 / POLL_MS) {        /* about every 0.3 s: has the configuration changed? */
            long a = stamp(cfg), b = stamp(overpath);
            ticks = 0;
            if (!test && access(testpath, F_OK) == 0) {       /* the menu's Input test: stop sending keys while it is open */
               release_all();
               if (ufd >= 0) emit(ufd, EV_SYN, SYN_REPORT, 0);
               close(hfd); hfd = -1;
               raw_mode();
               if (stop) break;
               if (!enabled) { fprintf(stderr, "vantage-gpio: input test over, GPIO is off: stopping\n"); break; }
               force = 1;                                       /* the lines were let go: reopen them below */
            }
            if (force || a != st_cfg || b != st_ov) {
               st_cfg = a; st_ov = b;
               release_all();
               if (ufd >= 0) emit(ufd, EV_SYN, SYN_REPORT, 0);
               close(hfd); hfd = -1;
               if (!load_cfg(cfg) || !npins || (!enabled && !test)) { fprintf(stderr, "vantage-gpio: the new settings can't be used; stopping\n"); break; }
               if (!open_lines(1)) break;
               for (i = 0; i < npins; i++) { pin[i].stable = 0; pin[i].state = 0; pin[i].sent = 0; }
               shift_held = shift_used = 0; shift_pin = -1;
               for (i = 0; i < npins; i++) if (pin[i].fn == shift_fn) shift_pin = i;
               fprintf(stderr, "vantage-gpio: settings reloaded: %d locations%s\n", npins, shift_pin >= 0 ? ", shift switch set" : "");
            }
         }
         if (ioctl(hfd, GPIOHANDLE_GET_LINE_VALUES_IOCTL, &data) < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr, "vantage-gpio: read failed: %s\n", strerror(errno)); break;
         }
         for (i = 0; i < npins; i++) {
            int down = active_low ? !data.values[i] : data.values[i];
            int was;
            if (down == pin[i].state) { pin[i].stable = 0; continue; }
            if (++pin[i].stable < need) continue;
            was = pin[i].state; pin[i].state = down; pin[i].stable = 0;
            if (test) { printf("GPIO%-2d  %-9s %s\n", pin[i].gpio, pin[i].name, down ? "pressed" : "released"), fflush(stdout); continue; }
            if (i == shift_pin) {
               if (down) { shift_held = 1; shift_used = 0; }
               else { shift_held = 0; if (!shift_used) tap(ufd, pin[i].key); }
               (void)was;
               continue;
            }
            if (down) {
               if (shift_held) {
                  shift_used = 1;
                  if (pin[i].skey) { pin[i].sent = pin[i].skey; emit(ufd, EV_KEY, pin[i].skey, 1); changed = 1; }
                  else pin[i].sent = 0;         /* shifted, with nothing set: it sends nothing */
               } else { pin[i].sent = pin[i].key; emit(ufd, EV_KEY, pin[i].key, 1); changed = 1; }
            } else if (pin[i].sent) { emit(ufd, EV_KEY, pin[i].sent, 0); pin[i].sent = 0; changed = 1; }
         }
         if (changed) emit(ufd, EV_SYN, SYN_REPORT, 0);
         pause_ms(POLL_MS);
      }
   }
   if (ufd >= 0) {   /* let go of anything held */
      release_all();
      emit(ufd, EV_SYN, SYN_REPORT, 0);
      ioctl(ufd, UI_DEV_DESTROY);
      close(ufd);
   }
   return 0;
}
