/*
 * vt_video.c - SDL2 display for VAntAGE on Linux / Raspberry Pi.
 *
 * Replaces twk.c (tweaked VGA modes) and vesa.c (VESA 2.0). VAntAGE renders
 * into an 8-bit, 512-byte-pitch buffer exactly as before; vt_present()
 * converts it through the emulated VGA DAC palette to RGB565 and lets the
 * GPU scale it (KMS/DRM + GLES2 on the Pi, no desktop needed).
 */
#include "vt_png.h"   /* 0.3: Up + Coin screen captures */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include "main.h"
#include "globals.h"
#include "twk.h"
#include "vt_platform.h"
int vt_capture_req;              /* 0.3: Up + Coin pressed - save this frame */
static void capture_save(void);

/* ---- globals that used to live in twk.c / vesa.c ---- */
int scr_x_size = 256;
int scr_y_size = 256;
int sdirt0, sdirt1, sdirt2, sdirt3, sdummy;
int dsize = 64;
int *dpage[5] = { &sdirt0, &sdirt1, &sdirt2, &sdirt3, &sdummy };
int dyoff;
int scrollingpos;
int vt_bordercol;
extern int scale, scrolling, crop;

/* ---- presentation settings ---- */
int vt_fullscreen = 1;
int vt_intscale = 0;
int vt_aspect = 1;
int vt_smooth = 0;
int vt_rotate_display = 0;
int vt_headless = 0;
int vt_maxframes = 0;
int vt_dumpframes = 0;
char vt_dumppath[256] = "frames";

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex, *slt;
static int slh, slsrc, sllev;
extern int scanlines;
int vt_scanlevel = 25;          /* r14: scanline strength in percent (100 = black gaps) */
extern int vsync;
static int texw, texh;
static uint16_t lut[256];
static uint32_t lut32[256];
static long framecount;
static int swmode;              /* 1 = no GPU renderer: draw into the window surface */
static int sw_cleared;
int vt_vsync_paced;             /* presents are paced by the display (vsync on a GPU) */

static void rebuild_lut(void)
{
   int i;
   SDL_Surface *ws = swmode ? SDL_GetWindowSurface(win) : NULL;
   for (i = 0; i < 256; i++) {
      unsigned r = vt_dac[i][0], g = vt_dac[i][1], b = vt_dac[i][2];   /* 0..63 */
      lut[i] = (uint16_t)(((r >> 1) << 11) | (g << 5) | (b >> 1));
      if (ws) lut32[i] = SDL_MapRGB(ws->format, (r << 2) | (r >> 4), (g << 2) | (g >> 4), (b << 2) | (b >> 4));
   }
   vt_dac_dirty = 0;
}

int vt_vsync_on;                /* presents wait for the display's vertical blank */
int vt_display_hz;

/* Create (or re-create, after the VSync menu option changes) the renderer.
   vsync=yes: every picture is shown at a vertical blank, so no tearing.
   The game is paced by the display itself when its frame rate equals the
   display's (soundpace=no, speed 100, 60 Hz screen); otherwise the timer
   paces it and vsync only keeps the picture tear-free. */
static int create_renderer(int verbose)
{
   extern int vt_pacing, vt_speed, soundpace, soundcard;
   SDL_RendererInfo ri;
   SDL_DisplayMode dm;
   int want, hz = 0, rate_matches;
   if (SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win), &dm) == 0) hz = dm.refresh_rate;
   vt_display_hz = hz;
   want = vsync || vt_pacing == 2;
   if (want && vt_pacing != 2 && hz && (hz < 59 || hz > 61)) {
      if (verbose)
         printf("Display: %d Hz - vsync turned off so games keep their speed.\n"
                "         Choose a 60 Hz mode (raspi-config > Display) for the smoothest picture.\n", hz);
      want = 0;
   } else if (verbose && hz)
      printf("Display: %d Hz\n", hz);
   ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | (want ? SDL_RENDERER_PRESENTVSYNC : 0));
   if (!ren) {                      /* the GLES hint may name a driver that isn't there */
      SDL_SetHint(SDL_HINT_RENDER_DRIVER, "");
      ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | (want ? SDL_RENDERER_PRESENTVSYNC : 0));
   }
   if (ren && SDL_GetRendererInfo(ren, &ri) == 0 && (ri.flags & SDL_RENDERER_SOFTWARE)) {
      SDL_DestroyRenderer(ren);
      ren = NULL;
   }
   if (!ren) {
      /* No GPU: SDL's software renderer scales the whole screen every frame,
         far too slow on a Pi Zero. Blit at an integer scale into the window
         surface instead and only update that rectangle. */
      if (!SDL_GetWindowSurface(win)) {
         fprintf(stderr, "VAntAGE: no renderer and no window surface: %s\n", SDL_GetError());
         return 0;
      }
      swmode = 1;
      vt_vsync_on = vt_vsync_paced = 0;
      if (verbose)
         printf("Video: %s, no GPU renderer - using the fast software path. For full speed run from the\n"
                "console with the KMS driver (dtoverlay=vc4-kms-v3d) or enable the desktop's GL driver.\n",
                SDL_GetCurrentVideoDriver());
      return 1;
   }
   rate_matches = !(soundpace && soundcard) && vt_speed == 100;
   vt_vsync_on = want && (ri.flags & SDL_RENDERER_PRESENTVSYNC);
   vt_vsync_paced = vt_vsync_on && (vt_pacing == 2 || (vt_pacing == 0 && rate_matches));
   if (verbose) {
      int w, h;
      SDL_GetRendererOutputSize(ren, &w, &h);
      printf("Video: %s, renderer %s%s, %dx%d, vsync %s\n", SDL_GetCurrentVideoDriver(), ri.name,
             (ri.flags & SDL_RENDERER_ACCELERATED) ? " (GPU)" : "", w, h,
             vt_vsync_paced ? "on (display paces the game)" : vt_vsync_on ? "on (tear-free, timer paces the game)" : "off");
   }
   return 1;
}

/* called by the main loop when the VSync menu option changes */
void vt_video_apply_vsync(void)
{
   if (vt_headless || swmode || !win) return;
   if (tex) SDL_DestroyTexture(tex);
   if (slt) SDL_DestroyTexture(slt);
   tex = slt = NULL;
   if (ren) SDL_DestroyRenderer(ren);
   ren = NULL;
   create_renderer(0);
}

int vt_video_init(void)
{
   Uint32 flags;
   if (vt_headless) return 1;
#if defined(__arm__) || defined(__aarch64__)
   /* the Pi's VideoCore GPU is driven through OpenGL ES 2 */
   if (!getenv("SDL_RENDER_DRIVER")) SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2");
#endif
   if (!SDL_WasInit(SDL_INIT_VIDEO) && SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
      fprintf(stderr, "VAntAGE: SDL video init failed: %s\n", SDL_GetError());
      return 0;
   }
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, vt_smooth ? "1" : "0");
   flags = SDL_WINDOW_SHOWN;
   if (vt_fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
   win = SDL_CreateWindow("pi-VAntAGE", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                          vt_fullscreen ? 0 : 672, vt_fullscreen ? 0 : 864, flags);
   if (!win) {
      fprintf(stderr, "VAntAGE: cannot create window: %s\n", SDL_GetError());
      return 0;
   }
   if (!create_renderer(1)) return 0;
   loginfo("Video driver %s, %s", SDL_GetCurrentVideoDriver(), swmode ? "software surface" : "GPU renderer");
   vt_dac_dirty = 1;
   SDL_ShowCursor(SDL_DISABLE);
   return 1;
}

void vt_video_shutdown(void)
{
   if (tex) SDL_DestroyTexture(tex);
   if (slt) SDL_DestroyTexture(slt);
   slt = NULL;
   if (ren) SDL_DestroyRenderer(ren);
   if (win) SDL_DestroyWindow(win);
   tex = NULL; ren = NULL; win = NULL;
}

void vt_set_title(const char *t) { if (win) SDL_SetWindowTitle(win, t); }

static void dump_ppm(const unsigned char *src, int xs, int ys)
{
   char name[512];
   FILE *f;
   int x, y;
   snprintf(name, sizeof name, "%s/frame%05ld.ppm", vt_dumppath, framecount);
   f = fopen(name, "wb");
   if (!f) return;
   fprintf(f, "P6\n%d %d\n255\n", xs, ys);
   for (y = 0; y < ys; y++)
      for (x = 0; x < xs; x++) {
         const unsigned char *c = vt_dac[src[y * 512 + x]];
         unsigned char rgb[3] = { (unsigned char)(c[0] * 255 / 63), (unsigned char)(c[1] * 255 / 63), (unsigned char)(c[2] * 255 / 63) };
         fwrite(rgb, 1, 3, f);
      }
   fclose(f);
}

/* software path: integer-scaled (1x-3x) blit straight into the window surface */
static void present_surface(const unsigned char *src, int xs, int ys)
{
   SDL_Surface *ws = SDL_GetWindowSurface(win);
   int rot = vt_rotate_display % 360, sideways = (rot == 90 || rot == 270);
   int ow, oh, sc, dw, dh, x0, y0, x, y, k;
   SDL_Rect r;
   if (!ws) return;
   ow = sideways ? ys : xs; oh = sideways ? xs : ys;
   sc = ws->w / ow; if (ws->h / oh < sc) sc = ws->h / oh;
   if (sc > 3) sc = 3;
   if (sc < 1) sc = 1;
   dw = ow * sc; dh = oh * sc;
   x0 = (ws->w - dw) / 2; y0 = (ws->h - dh) / 2;
   if (x0 < 0) x0 = 0;
   if (y0 < 0) y0 = 0;
   if (!sw_cleared) { SDL_FillRect(ws, NULL, SDL_MapRGB(ws->format, 0, 0, 0)); SDL_UpdateWindowSurface(win); sw_cleared = 1; }
   if (SDL_MUSTLOCK(ws)) SDL_LockSurface(ws);
   {
      int bpp = ws->format->BytesPerPixel;
      int rows = oh, cols = ow;
      if (y0 + dh > ws->h) rows = (ws->h - y0) / sc;
      if (x0 + dw > ws->w) cols = (ws->w - x0) / sc;
      for (y = 0; y < rows; y++) {
         const unsigned char *p;
         int step;
         uint8_t *line = (uint8_t *)ws->pixels + (y0 + y * sc) * ws->pitch + x0 * bpp;
         switch (rot) {                 /* start pixel and walk direction in the game buffer */
         case 90:  p = src + (ys - 1) * 512 + y;  step = -512; break;
         case 180: p = src + (ys - 1 - y) * 512 + xs - 1; step = -1; break;
         case 270: p = src + (xs - 1 - y);         step = 512; break;
         default:  p = src + y * 512;              step = 1; break;
         }
         if (bpp == 4) {
            uint32_t *d = (uint32_t *)line;
            if (sc == 1)      for (x = 0; x < cols; x++, p += step) d[x] = lut32[*p];
            else if (sc == 2) for (x = 0; x < cols; x++, p += step, d += 2) { uint32_t c = lut32[*p]; d[0] = c; d[1] = c; }
            else              for (x = 0; x < cols; x++, p += step, d += 3) { uint32_t c = lut32[*p]; d[0] = c; d[1] = c; d[2] = c; }
         } else {
            uint16_t *d = (uint16_t *)line;
            if (sc == 1)      for (x = 0; x < cols; x++, p += step) d[x] = (uint16_t)lut32[*p];
            else if (sc == 2) for (x = 0; x < cols; x++, p += step, d += 2) { uint16_t c = (uint16_t)lut32[*p]; d[0] = c; d[1] = c; }
            else              for (x = 0; x < cols; x++, p += step, d += 3) { uint16_t c = (uint16_t)lut32[*p]; d[0] = c; d[1] = c; d[2] = c; }
         }
         /* repeat the line for the vertical scale; darken the last one for scanlines */
         for (k = 1; k < sc; k++) {
            uint8_t *dl = line + k * ws->pitch;
            if (scanlines && vt_scanlevel > 0 && k == sc - 1) {
               /* r14: darken by vt_scanlevel (r13: always half) */
               uint32_t f = 256 - (uint32_t)(230 * (vt_scanlevel > 100 ? 100 : vt_scanlevel) / 100);
               if (bpp == 4) {
                  uint32_t *sp = (uint32_t *)line, *dp = (uint32_t *)dl;
                  for (x = 0; x < dw; x++) {
                     uint32_t c = sp[x];
                     dp[x] = (((c & 0x00ff00ffu) * f >> 8) & 0x00ff00ffu) | (((c & 0x0000ff00u) * f >> 8) & 0x0000ff00u) | (c & 0xff000000u);
                  }
               } else {
                  uint16_t *sp = (uint16_t *)line, *dp = (uint16_t *)dl;
                  for (x = 0; x < dw; x++) {
                     uint32_t c = sp[x];
                     dp[x] = (uint16_t)((((c & 0xf81fu) * f >> 8) & 0xf81fu) | (((c & 0x07e0u) * f >> 8) & 0x07e0u));
                  }
               }
            } else
               memcpy(dl, line, (size_t)cols * sc * bpp);
         }
      }
   }
   if (SDL_MUSTLOCK(ws)) SDL_UnlockSurface(ws);
   r.x = x0; r.y = y0; r.w = dw; r.h = dh;
   SDL_UpdateWindowSurfaceRects(win, &r, 1);
   if (vt_capture_req) capture_save();
}

/* ---- -snapshot: score candidate frames in memory, write only the best ---- */
char vt_snapfile[256];
int vt_snapstart = 300, vt_snapstep = 60;
long vt_curframe;
static unsigned char *snap_best;
static int snap_bw, snap_bh, snap_bscore = -1;
static long snap_bframe;

static void snap_candidate(const unsigned char *src, int xs, int ys)
{
   static unsigned char *buf;
   static size_t bufsz;
   unsigned char seen[4096 / 8], pal[256][3];
   int x, y, distinct = 0, lit = 0, score;
   size_t need = (size_t)xs * ys * 3;
   if (need > bufsz) { free(buf); buf = malloc(need); bufsz = buf ? need : 0; if (!buf) return; }
   for (x = 0; x < 256; x++) {
      pal[x][0] = (unsigned char)(vt_dac[x][0] * 255 / 63);
      pal[x][1] = (unsigned char)(vt_dac[x][1] * 255 / 63);
      pal[x][2] = (unsigned char)(vt_dac[x][2] * 255 / 63);
   }
   memset(seen, 0, sizeof seen);
   for (y = 0; y < ys; y++)
      for (x = 0; x < xs; x++) {
         const unsigned char *c = pal[src[y * 512 + x]];
         unsigned char *p = buf + ((size_t)y * xs + x) * 3;
         int key = (c[0] >> 4) << 8 | (c[1] >> 4) << 4 | (c[2] >> 4);
         p[0] = c[0]; p[1] = c[1]; p[2] = c[2];
         if (!(seen[key >> 3] & (1 << (key & 7)))) { seen[key >> 3] |= 1 << (key & 7); distinct++; }
         if (c[0] + c[1] + c[2] > 60) lit++;
      }
   score = distinct * 100 + lit * 100 / (xs * ys);
   if (score > snap_bscore) {          /* keep this one: swap buffers */
      unsigned char *t = snap_best;
      snap_best = buf; buf = t;
      bufsz = (snap_bw * snap_bh * 3 > 0 && t) ? (size_t)snap_bw * snap_bh * 3 : 0;
      if (!buf) bufsz = 0;
      snap_bw = xs; snap_bh = ys; snap_bscore = score; snap_bframe = framecount;
   }
}

void vt_snap_finish(void)
{
   char tmp[300];
   FILE *f;
   if (!vt_snapfile[0] || !snap_best) return;
   snprintf(tmp, sizeof tmp, "%s.part", vt_snapfile);
   f = fopen(tmp, "wb");
   if (!f) return;
   fprintf(f, "P6\n%d %d\n255\n", snap_bw, snap_bh);
   if (fwrite(snap_best, 1, (size_t)snap_bw * snap_bh * 3, f) != (size_t)snap_bw * snap_bh * 3) { fclose(f); unlink(tmp); return; }
   fclose(f);
   rename(tmp, vt_snapfile);
   printf("snapshot: frame %ld (score %d) -> %s\n", snap_bframe, snap_bscore, vt_snapfile);
}

/* 0.3: Up + Coin saves the screen as shown - scaled, with scanlines - to
   capture/<game>-YYYYMMDD-HHMMSS.png */
static void capture_save(void)
{
   extern pBOARD pBoard;
   char fn[300];
   unsigned char *px = NULL;
   int w = 0, h = 0, ok = 0;
   vt_capture_req = 0;
   vt_capture_name(fn, sizeof fn, pBoard ? pBoard->name : "game");
   if (ren) {
      SDL_GetRendererOutputSize(ren, &w, &h);
      if (w > 0 && h > 0 && (px = malloc((size_t)w * h * 3)) != NULL &&
          SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_RGB24, px, w * 3) == 0)
         ok = vt_write_png(fn, px, w, h, w * 3);
   } else if (win) {                    /* the software path draws into the window surface */
      SDL_Surface *ws = SDL_GetWindowSurface(win), *c = ws ? SDL_ConvertSurfaceFormat(ws, SDL_PIXELFORMAT_RGB24, 0) : NULL;
      if (c) { ok = vt_write_png(fn, c->pixels, c->w, c->h, c->pitch); SDL_FreeSurface(c); }
   }
   free(px);
   if (ok) printf("Screen capture saved: %s\n", fn);
   else printf("Screen capture failed: %s\n", SDL_GetError());
   fflush(stdout);
}

void vt_present(const unsigned char *src, int xs, int ys)
{
   void *pixels;
   int pitch, x, y, ww, wh;
   SDL_Rect dst;
   double ar, scale;

   framecount++;
   if (vt_snapfile[0]) {
      framecount = vt_curframe;
      if (framecount >= vt_snapstart && (framecount - vt_snapstart) % vt_snapstep == 0)
         snap_candidate(src, xs, ys);
   }
   if (vt_headless) {
      if (vt_dumpframes && (framecount % vt_dumpframes) == 0) dump_ppm(src, xs, ys);
      return;
   }
   if (vt_dac_dirty) rebuild_lut();
   if (swmode) { present_surface(src, xs, ys); return; }
   if (!ren) return;

   if (!tex || texw != xs || texh != ys) {
      if (tex) SDL_DestroyTexture(tex);
      tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, xs, ys);
      texw = xs; texh = ys;
   }
   if (SDL_LockTexture(tex, NULL, &pixels, &pitch) == 0) {
      for (y = 0; y < ys; y++) {
         uint16_t *d = (uint16_t *)((uint8_t *)pixels + y * pitch);
         const unsigned char *s = src + y * 512;
         for (x = 0; x < xs; x++) d[x] = lut[s[x]];
      }
      SDL_UnlockTexture(tex);
   }

   SDL_GetRendererOutputSize(ren, &ww, &wh);
   {
      int rot = vt_rotate_display % 360;
      int sideways = (rot == 90 || rot == 270);
      double w = xs, h = ys;
      /* arcade monitors are 4:3 - a portrait game fills a 3:4 screen */
      if (vt_aspect) ar = (xs >= ys) ? 4.0 / 3.0 : 3.0 / 4.0;
      else ar = w / h;
      if (sideways) ar = 1.0 / ar;
      {
         double fw = ww, fh = wh;
         double dh = fh, dw = dh * ar;
         if (dw > fw) { dw = fw; dh = dw / ar; }
         if (vt_intscale) {
            double base = sideways ? w : h;
            scale = (double)(int)(dh / base);
            if (scale >= 1.0) { dh = base * scale; dw = dh * ar; }
         }
         dst.w = (int)dw; dst.h = (int)dh;
         if (sideways) { int t = dst.w; dst.w = dst.h; dst.h = t; }
         dst.x = (ww - dst.w) / 2;
         dst.y = (wh - dst.h) / 2;
      }
      SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
      SDL_RenderClear(ren);
      if (rot) SDL_RenderCopyEx(ren, tex, NULL, &dst, rot, NULL, SDL_FLIP_NONE);
      else SDL_RenderCopy(ren, tex, NULL, &dst);
      if (scanlines && vt_scanlevel > 0) {
         /* r14: a 1-pixel-wide overlay made at the picture's real height on
            screen, so every line is the same at any scale (r13 stretched a
            2-rows-per-line pattern, which gave uneven, heavy bands).  Each
            screen row is darkened by how close it lies to the gap between two
            game lines, averaged over the row, times vt_scanlevel. */
         int oh = dst.h;           /* height across the game's lines, before rotation */
         if (!slt || slh != oh || slsrc != ys || sllev != vt_scanlevel) {
            uint32_t *px = (uint32_t *)malloc((size_t)oh * 4);
            int i, k;
            if (slt) SDL_DestroyTexture(slt);
            SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");   /* crisp lines (SDL 2.0.10 safe) */
            slt = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, 1, oh);
            SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, vt_smooth ? "1" : "0");
            if (slt && px) {
               double maxa = 255.0 * 0.9 * (vt_scanlevel > 100 ? 100 : vt_scanlevel) / 100.0;
               for (i = 0; i < oh; i++) {
                  double w = 0;
                  for (k = 0; k < 8; k++) {          /* 8 samples across the row */
                     double sp = (i + (k + 0.5) / 8.0) * ys / oh, f = sp - (int)sp;
                     w += 0.5 + 0.5 * cos(2 * M_PI * f);   /* 1 at the gap, 0 mid-line */
                  }
                  w /= 8;
                  w = w * w * (3 - 2 * w);           /* narrower gaps, fuller lines */
                  px[i] = (uint32_t)(maxa * w + 0.5);   /* RGBA8888: black, this alpha */
               }
               SDL_UpdateTexture(slt, NULL, px, 4);
               SDL_SetTextureBlendMode(slt, SDL_BLENDMODE_BLEND);
            }
            free(px);
            slh = oh; slsrc = ys; sllev = vt_scanlevel;
         }
         if (slt) {
            if (rot) SDL_RenderCopyEx(ren, slt, NULL, &dst, rot, NULL, SDL_FLIP_NONE);
            else SDL_RenderCopy(ren, slt, NULL, &dst);
         }
      }
   }
   if (vt_capture_req) capture_save();
   SDL_RenderPresent(ren);
}

/* ---- twk.c API kept for the drivers and the in-game UI ---- */
void fastclear(void)
{
   pBYTE d = pBoard->pScreen;
   int xs = pBoard->boardScreen[realorient].xsize, ys = pBoard->boardScreen[realorient].ysize, y;
   int n = ((unsigned)xs >> 2) * 4;
   for (y = ys; y != 0; y--) { memset(d, 0, n); d += n + (512 - xs); }
}

void fastclearcolor(int col)
{
   pBYTE d = pBoard->pScreen;
   int xs = pBoard->boardScreen[realorient].xsize, ys = pBoard->boardScreen[realorient].ysize, y;
   int n = ((unsigned)xs >> 2) * 4;
   for (y = ys; y != 0; y--) { memset(d, col & 0xff, n); d += n + (512 - xs); }
}

void setupdirty(int ysize)
{
   dsize = ysize >> 2;
   if (dsize <= 0) dsize = 1;
   sdirt0 = sdirt1 = sdirt2 = sdirt3 = 1;
   dpage[0] = &sdirt0; dpage[1] = &sdirt1; dpage[2] = &sdirt2; dpage[3] = &sdirt3; dpage[4] = &sdummy;
   dyoff = pBoard->boardScreen[realorient].yoff;
}

void choosetweakmode(int mode)
{
   (void)mode;
   scale = 0;                      /* the GPU scales; no VGA cropping modes */
   scrolling = 0;
   crop = 0;
   scr_x_size = pBoard->boardScreen[realorient].xsize;
   scr_y_size = pBoard->boardScreen[realorient].ysize;
}

#include "twk_lc.h"
void setstdpal(void)
{
   int n;
   pBYTE table = intpal;
   for (n = 0; n < 256; n++) {
      outportb(0x3c8, n);
      outportb(0x3c9, (*table++) & 63);
      outportb(0x3c9, (*table++) & 63);
      outportb(0x3c9, (*table++) & 63);
   }
}

void clearvesamem(int col) { vt_bordercol = col; }
void settweakmode(void) { }
void setarcademode(void) { }
void setgmode(int mode) { (void)mode; }
void waitsync(void) { }
void waitsync2(void) { }
void centermode(int cx, int cy) { (void)cx; (void)cy; }
int  movescreen(int xm, int ym) { (void)xm; (void)ym; return 0; }
int  adjusttweaktotals(int h, int v) { (void)h; (void)v; return 0; }
void readtweakvals(void) { }
void writetweakvals(void) { }
void getcurtweakvals(int *ht, int *vt, int *cx, int *cy) { *ht = 0; *vt = 0; *cx = 0; *cy = 0; }
void setcurtweakvals(int ht, int vt, int cx, int cy) { (void)ht; (void)vt; (void)cx; (void)cy; }
void calcvideorates(float *h, float *v) { *h = 31.47f; *v = 60.0f; }
void pandisplay(void) { }
void dumpsettings(void) { }
int  getvesainfo(void) { return 0; }
void clearvesa(void) { }
int  getvesamode(int *xs, int *ys, int *mode) { (void)xs; (void)ys; (void)mode; return 0; }
int setvesamode(int mode) { (void)mode; return 0; }
