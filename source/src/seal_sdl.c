/*
 * seal_sdl.c - the SEAL 1.07 voice API that VAntAGE uses, implemented as a
 * software mixer on top of SDL2 audio (ALSA on the Raspberry Pi).
 *
 * Waves are mixed straight from lpData, like SEAL's "DMA memory", so
 * VAntAGE's streamed sound (rewritten every frame) and the Namco wavetable
 * updates behave as they did on a Sound Blaster. AGetVoicePosition() is
 * extrapolated between audio callbacks so the per-frame stream sync loop in
 * sound.c sees a smoothly advancing position.
 */
#include <SDL.h>
#include "sysvol.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "audio.h"
#include "vt_platform.h"

#define MAXVOICES 32

typedef struct {
   int used;
   LPAUDIOWAVE wave;
   int playing;
   uint64_t pos;       /* 32.32 fixed point sample position */
   uint64_t step;      /* 32.32: source samples per mixer sample */
   LONG freq;
   int vol;            /* 0..64 */
} VOICE;

static VOICE voices[MAXVOICES];
static SDL_AudioDeviceID dev;
static int mix_rate = 22050;   /* VAntAGE's sample rate: the voices' clock */
static int out_rate = 48000;   /* the sound device's own rate */
static int master = 256;       /* 0..256 */
static uint64_t cb_counter;    /* performance counter at last callback */
static int cb_samples;
int vt_audio_ok;
int vt_soundfilter = 1;        /* 1 = gentle arcade-cabinet low-pass */
int vt_audiorate = 48000;      /* rate asked of the sound device */

/* ---- sound quality (r10) ----
   1. Each voice is read by area sampling: every mixer sample is the average
      of the source over the time it covers, the way a DAC's stepped output
      is heard.  Rates that don't divide evenly (samples played at a set
      pitch, the stream voices' tiny rate corrections, Namco wavetables)
      blend smoothly instead of repeating or dropping samples, which
      sounded rough and added noise across the whole spectrum.
   2. The mix, at VAntAGE's rate, is converted to the device's own rate
      (48 kHz for HDMI and the Pi's headphone jack) with a 32-tap windowed-
      sinc filter, instead of leaving it to ALSA's plain linear converter.
   3. A DC blocker (AC coupling, like the cabinet amplifier), an optional
      gentle low-pass, and a soft limiter instead of hard clipping. */
#define TAPS   32
#define PHASES 512
static int16_t fir[PHASES + 1][TAPS];   /* Q14 */
#define HIST   16384
static int16_t hist[HIST];     /* mixed samples at mix_rate, a quarter scale */
static float macc[HIST];       /* scratch for mixing voices */
static int hfill;              /* samples in hist */
static uint64_t tpos;          /* 32.32 position of the next output in hist */
static uint64_t tstep;         /* 32.32 mix_rate / out_rate */
static float dc_x1, dc_y1, dc_r, lp_y, lp_k, gain_out = 0.7f;   /* r9: 0.5 */

static double bessel_i0(double x)
{
   double s = 1, t = 1;
   int k;
   for (k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
   return s;
}

static void build_fir(void)
{
   /* cutoff just below the lower Nyquist of the two rates, in cycles per
      input sample; Kaiser window, beta 7.5 */
   double fc = 0.46 * (mix_rate < out_rate ? mix_rate : out_rate) / (double)mix_rate;
   double beta = 7.5, i0b = bessel_i0(beta);
   int ph, k;
   for (ph = 0; ph <= PHASES; ph++) {
      double frac = (double)ph / PHASES, sum = 0, h[TAPS];
      for (k = 0; k < TAPS; k++) {
         double d = (k - TAPS / 2 + 1) - frac;            /* distance in input samples */
         double x = d / (TAPS / 2.0), w, sn;
         w = (x <= -1 || x >= 1) ? 0 : bessel_i0(beta * sqrt(1 - x * x)) / i0b;
         sn = d == 0 ? 2 * fc : sin(2 * M_PI * fc * d) / (M_PI * d);
         h[k] = sn * w;
         sum += h[k];
      }
      for (k = 0; k < TAPS; k++) fir[ph][k] = (int16_t)lrint(h[k] / sum * 16384.0);   /* unity gain at DC */
   }
   tstep = (uint64_t)((double)mix_rate / out_rate * 4294967296.0);
   dc_r = (float)exp(-2 * M_PI * 12.0 / out_rate);                     /* 12 Hz high-pass */
   lp_k = (float)(1 - exp(-2 * M_PI * 7500.0 / out_rate));               /* 7.5 kHz low-pass */
   memset(hist, 0, sizeof hist);
   hfill = TAPS;                 /* start with a little silence for the filter */
   tpos = (uint64_t)(TAPS / 2) << 32;
   dc_x1 = dc_y1 = lp_y = 0;
}

/* round to nearest without a library call (lrintf is one on the Pi) */
static inline int rnd(float f) { return (int)(f >= 0 ? f + 0.5f : f - 0.5f); }

static inline int voice_src(LPAUDIOWAVE w, int is16, uint32_t p)
{
   return is16 ? ((int16_t *)w->lpData)[p] : ((int8_t *)w->lpData)[p] * 256;
}

/* add n mixer samples of one voice to acc[] */
static void mix_voice(VOICE *vc, float *acc, int n)
{
   LPAUDIOWAVE w = vc->wave;
   uint32_t len_s, ls, le;
   int is16, loop, i;
   float vol;
   uint64_t step = vc->step;
   const float inv = 1.0f / 4294967296.0f;
   if (!step) return;
   is16 = (w->wFormat & AUDIO_FORMAT_16BITS) != 0;
   loop = (w->wFormat & AUDIO_FORMAT_LOOP) != 0;
   len_s = is16 ? w->dwLength / 2 : w->dwLength;
   ls = w->dwLoopStart;
   le = w->dwLoopEnd ? w->dwLoopEnd : len_s;
   if (le > len_s) le = len_s;
   if (loop && ls >= le) loop = 0;
   if (!len_s) { vc->playing = 0; return; }
   if (step <= ((uint64_t)1 << 32)) {
      /* fast path, at most one source sample per mixer sample (streams,
         samples at their own rate): the average is the current sample, or a
         blend with the next one when the window crosses into it */
      uint32_t end = loop ? le : len_s;
      float invstep = 1.0f / ((float)step * inv), fv = (float)vc->vol / 64.0f;
      uint64_t p = vc->pos;
      for (i = 0; i < n; i++) {
         uint32_t idx = (uint32_t)(p >> 32), frac = (uint32_t)p;
         float a;
         if (idx >= end) {
            if (!loop) { vc->playing = 0; break; }
            p -= (uint64_t)(le - ls) << 32;
            idx = (uint32_t)(p >> 32);
            if (idx >= end) { vc->playing = 0; break; }
         }
         a = (float)voice_src(w, is16, idx);
         if ((uint64_t)frac + step > ((uint64_t)1 << 32)) {
            uint32_t nx = idx + 1;
            float s1, wt = (float)((uint64_t)frac + step - ((uint64_t)1 << 32)) * inv * invstep;
            if (nx >= end) nx = loop ? ls : idx;      /* a one-shot ends on its last sample */
            s1 = (float)voice_src(w, is16, nx);
            a += (s1 - a) * wt;
         }
         acc[i] += a * fv;
         p += step;
      }
      if (loop) while ((uint32_t)(p >> 32) >= le) p -= (uint64_t)(le - ls) << 32;
      vc->pos = p;
      return;
   }
   vol = (float)vc->vol / (64.0f * (float)step * inv);
   for (i = 0; i < n; i++) {
      uint64_t p = vc->pos, rem = step;
      float a = 0;
      while (rem) {
         uint32_t idx = (uint32_t)(p >> 32);
         uint64_t left, seg;
         if (idx >= (loop ? le : len_s)) {
            if (loop) { p -= (uint64_t)(le - ls) << 32; continue; }
            vc->playing = 0;
            break;
         }
         left = ((uint64_t)1 << 32) - (p & 0xffffffffu);
         seg = rem < left ? rem : left;
         a += (float)voice_src(w, is16, idx) * ((float)seg * inv);
         p += seg;
         rem -= seg;
      }
      if (loop) while ((uint32_t)(p >> 32) >= le) p -= (uint64_t)(le - ls) << 32;
      vc->pos = p;
      acc[i] += a * vol;
      if (!vc->playing) break;
   }
}

/* make n more mixed samples at mix_rate, appended to hist[] */
static void mix_block(int n)
{
   int v, i;
   float *acc = macc;
   int16_t *o = hist + hfill;
   memset(acc, 0, (size_t)n * sizeof(float));
   for (v = 0; v < MAXVOICES; v++) {
      VOICE *vc = &voices[v];
      if (vc->used && vc->playing && vc->wave && vc->wave->lpData) mix_voice(vc, acc, n);
   }
   for (i = 0; i < n; i++) {          /* quarter scale: room for four full-scale voices */
      int q = rnd(acc[i] * 0.25f);
      o[i] = (int16_t)(q > 32767 ? 32767 : q < -32768 ? -32768 : q);
   }
   hfill += n;
}

extern volatile int vt_attract_quiet;   /* r39: attract-mode sound off (vt_input.c) */
static float att_g = 1.0f;
static float sys_g = 1.0f;   /* 0.4.8: system volume from the menu (VANTAGE_SYSVOL, 0 to 11) */
static void mix_cb(void *ud, Uint8 *stream, int len)
{
   int16_t *out = (int16_t *)stream;
   int n = len / 2, i, need, drop;
   float g = gain_out * sys_g * (float)master / 256.0f * 4.0f / 16384.0f;   /* undo quarter scale and Q14 */
   (void)ud;
   /* input samples needed for n outputs, plus the filter's reach */
   need = (int)((tpos + tstep * (uint64_t)n) >> 32) + TAPS / 2 + 2;
   if (need > HIST) need = HIST;
   if (need > hfill) mix_block(need - hfill);
   for (i = 0; i < n; i++) {
      uint32_t i0 = (uint32_t)(tpos >> 32);
      const int16_t *h = fir[(uint32_t)(tpos & 0xffffffffu) >> (32 - 9)];   /* 512 phases */
      const int16_t *x = hist + i0 - TAPS / 2 + 1;
      int32_t acc = 0;
      float y, z;
      int k;
      if (i0 + TAPS / 2 >= (uint32_t)hfill) { out[i] = 0; continue; }
      /* 16x16-bit multiply-accumulates: single-cycle on the Pi Zero's ARM11 */
      for (k = 0; k < TAPS; k++) acc += (int32_t)x[k] * h[k];
      y = (float)acc;
      tpos += tstep;
      /* AC coupling */
      z = y - dc_x1 + dc_r * dc_y1;
      dc_x1 = y; dc_y1 = z;
      if (vt_soundfilter) { lp_y += lp_k * (z - lp_y); z = lp_y; }
      if (vt_attract_quiet ? att_g > 0.0f : att_g < 1.0f) {   /* r39: ~40 ms fade */
         att_g += vt_attract_quiet ? -1.0f / 2000.0f : 1.0f / 2000.0f;
         if (att_g < 0.0f) att_g = 0.0f;
         if (att_g > 1.0f) att_g = 1.0f;
      }
      z *= g * att_g;
      /* soft limiter: linear to 24000, then eases towards full scale */
      if (z > 24000.0f) z = 24000.0f + 8767.0f * tanhf((z - 24000.0f) / 8767.0f);
      else if (z < -24000.0f) z = -24000.0f - 8767.0f * tanhf((-z - 24000.0f) / 8767.0f);
      out[i] = (int16_t)rnd(z);
   }
   /* drop history the filter no longer needs */
   drop = (int)(tpos >> 32) - TAPS / 2 - 1;
   if (drop > 0) {
      memmove(hist, hist + drop, (size_t)(hfill - drop) * sizeof(int16_t));
      hfill -= drop;
      tpos -= (uint64_t)drop << 32;
   }
   cb_counter = SDL_GetPerformanceCounter();
   cb_samples = n;
}

static inline void lock(void) { if (dev) SDL_LockAudioDevice(dev); }
static inline void unlock(void) { if (dev) SDL_UnlockAudioDevice(dev); }

UINT AInitialize(void) { memset(voices, 0, sizeof voices); return AUDIO_ERROR_NONE; }

UINT AOpenAudio(LPAUDIOINFO info)
{
   SDL_AudioSpec want, have;
   if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
      return AUDIO_ERROR_NODEVICE;
   { const char *sv = getenv("VANTAGE_SYSVOL"); if (sv && *sv) sys_g = sysvol_gain(atoi(sv)); }
   SDL_zero(want);
   mix_rate = info->nSampleRate ? info->nSampleRate : 22050;
   want.freq = vt_audiorate >= 8000 ? vt_audiorate : mix_rate;
   {
      const char *e = getenv("VANTAGE_AUDIO_RATE");
      if (e && atoi(e) >= 8000) want.freq = atoi(e);
   }
   want.format = AUDIO_S16SYS;
   want.channels = 1;
   want.samples = want.freq > 32000 ? 1024 : 512;     /* about 21 ms either way */
   {
      const char *e = getenv("VANTAGE_AUDIO_SAMPLES");
      if (e && atoi(e) >= 64) want.samples = (Uint16)atoi(e);
   }
   want.callback = mix_cb;
   dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
   if (!dev) return AUDIO_ERROR_NODEVICE;
   out_rate = have.freq;
   build_fir();
   printf("Audio: %d Hz device, sound made at %d Hz%s\n", out_rate, mix_rate, vt_soundfilter ? ", cabinet filter on" : "");
   vt_audio_ok = 1;
   SDL_PauseAudioDevice(dev, 0);
   return AUDIO_ERROR_NONE;
}

UINT ACloseAudio(void)
{
   if (dev) { SDL_CloseAudioDevice(dev); dev = 0; }
   vt_audio_ok = 0;
   return AUDIO_ERROR_NONE;
}

UINT AOpenVoices(UINT n) { (void)n; return AUDIO_ERROR_NONE; }
UINT ACloseVoices(void) { lock(); memset(voices, 0, sizeof voices); unlock(); return AUDIO_ERROR_NONE; }
UINT AUpdateAudio(void) { return AUDIO_ERROR_NONE; }

/* Called by sound.c's stream-sync busy loop: yield briefly instead of
   spinning, the mixer runs in SDL's audio thread. */
UINT AUpdateAudioEx(UINT n) { (void)n; return AUDIO_ERROR_NONE; }   /* mixing runs in SDL's thread */

UINT ASetAudioMixerValue(UINT ch, UINT v) { (void)ch; master = (int)(v > 256 ? 256 : v); return AUDIO_ERROR_NONE; }

UINT ACreateAudioVoice(LPHAC h)
{
   int i;
   lock();
   for (i = 0; i < MAXVOICES; i++)
      if (!voices[i].used) {
         memset(&voices[i], 0, sizeof voices[i]);
         voices[i].used = 1;
         voices[i].vol = 64;
         *h = i;
         unlock();
         return AUDIO_ERROR_NONE;
      }
   unlock();
   return AUDIO_ERROR_NOMEMORY;
}

UINT ADestroyAudioVoice(HAC h) { if (h >= 0 && h < MAXVOICES) { lock(); voices[h].used = 0; voices[h].playing = 0; unlock(); } return AUDIO_ERROR_NONE; }

UINT ACreateAudioData(LPAUDIOWAVE w)
{
   w->lpData = (LPBYTE)calloc(w->dwLength + 16, 1);
   return w->lpData ? AUDIO_ERROR_NONE : AUDIO_ERROR_NOMEMORY;
}

UINT ADestroyAudioData(LPAUDIOWAVE w)
{
   int i;
   lock();
   for (i = 0; i < MAXVOICES; i++) if (voices[i].wave == w) { voices[i].wave = NULL; voices[i].playing = 0; }
   unlock();
   free(w->lpData);
   w->lpData = NULL;
   return AUDIO_ERROR_NONE;
}

UINT AWriteAudioData(LPAUDIOWAVE w, DWORD off, UINT n) { (void)w; (void)off; (void)n; return AUDIO_ERROR_NONE; }

static void setstep(VOICE *v)
{
   double r = (double)v->freq / (double)mix_rate;
   v->step = (uint64_t)(r * 4294967296.0);
}

UINT APrimeVoice(HAC h, LPAUDIOWAVE w)
{
   VOICE *v;
   if (h < 0 || h >= MAXVOICES) return AUDIO_ERROR_NONE;
   lock();
   v = &voices[h];
   v->wave = w;
   v->pos = 0;
   v->playing = 0;
   if (w) { v->freq = w->nSampleRate; setstep(v); }
   unlock();
   return AUDIO_ERROR_NONE;
}

UINT APlayVoice(HAC h, LPAUDIOWAVE w)
{
   APrimeVoice(h, w);
   if (h >= 0 && h < MAXVOICES) { lock(); voices[h].playing = 1; unlock(); }
   return AUDIO_ERROR_NONE;
}

UINT AStartVoice(HAC h) { if (h >= 0 && h < MAXVOICES) { lock(); if (voices[h].wave) voices[h].playing = 1; unlock(); } return AUDIO_ERROR_NONE; }
UINT AStopVoice(HAC h)  { if (h >= 0 && h < MAXVOICES) { lock(); voices[h].playing = 0; unlock(); } return AUDIO_ERROR_NONE; }

UINT AGetVoicePosition(HAC h, LPLONG p)
{
   VOICE *v;
   uint64_t pos;
   double el;
   if (h < 0 || h >= MAXVOICES) { *p = 0; return AUDIO_ERROR_NONE; }
   lock();
   v = &voices[h];
   pos = v->pos;
   /* extrapolate from the last callback so the position moves smoothly */
   el = (double)(SDL_GetPerformanceCounter() - cb_counter) / (double)SDL_GetPerformanceFrequency();
   if (cb_samples && el > 0) {
      double maxel = (double)cb_samples / out_rate;
      if (el > maxel) el = maxel;
      pos += (uint64_t)(el * mix_rate * (double)v->step);
   }
   if (v->wave) {
      LPAUDIOWAVE w = v->wave;
      uint32_t len_s = (w->wFormat & AUDIO_FORMAT_16BITS) ? w->dwLength / 2 : w->dwLength;
      uint32_t ls = w->dwLoopStart, le = w->dwLoopEnd ? w->dwLoopEnd : len_s;
      uint32_t ip = (uint32_t)(pos >> 32);
      if ((w->wFormat & AUDIO_FORMAT_LOOP) && le > ls)
         while (ip >= le) ip -= (le - ls);
      else if (ip > len_s) ip = len_s;
      *p = (LONG)ip;
   } else
      *p = 0;
   unlock();
   return AUDIO_ERROR_NONE;
}

UINT ASetVoicePosition(HAC h, LONG pos) { if (h >= 0 && h < MAXVOICES) { lock(); voices[h].pos = (uint64_t)(uint32_t)pos << 32; unlock(); } return AUDIO_ERROR_NONE; }

UINT AGetVoiceStatus(HAC h, LPBOOL st)
{
   if (h < 0 || h >= MAXVOICES) { *st = 1; return AUDIO_ERROR_NONE; }
   lock();
   *st = !voices[h].playing;
   unlock();
   return AUDIO_ERROR_NONE;
}

UINT ASetVoiceFrequency(HAC h, LONG f)
{
   if (h >= 0 && h < MAXVOICES) { lock(); voices[h].freq = f; setstep(&voices[h]); unlock(); }
   return AUDIO_ERROR_NONE;
}

UINT ASetVoiceVolume(HAC h, UINT vol)
{
   if (h >= 0 && h < MAXVOICES) { lock(); voices[h].vol = (int)(vol > 64 ? 64 : vol); unlock(); }
   return AUDIO_ERROR_NONE;
}

UINT ASetVoicePanning(HAC h, UINT pan) { (void)h; (void)pan; return AUDIO_ERROR_NONE; }
