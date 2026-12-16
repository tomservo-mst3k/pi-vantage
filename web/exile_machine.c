/*
 * exile_machine.c - a small Scramble-type board for running Exile in a web
 * browser (compiled to WebAssembly) or natively for testing.
 *
 * The Z80s are pi-VAntAGE's cz80 core (same behaviour as the Raspberry Pi
 * build). Video, inputs and timing follow pi-VAntAGE's Scramble driver as
 * used for Exile; the two AY-3-8910 sound chips are emulated here.
 *
 * Exile is free software under the GNU GPL, version 3 or later. cz80.c and
 * the pi-VAntAGE driver behaviour it follows are under the VAntAGE licence
 * (free for non-commercial use, source must accompany derived works).
 */
#include <stdint.h>
#include <string.h>
#include "mz80.h"

/* ---------------- machine state ---------------- */
static uint8_t mainmem[0x10000];
static uint8_t sndmem[0x10000];
static uint8_t gfx[0x1000];          /* plane 0 at 0x000, plane 1 at 0x800 */
static uint8_t prom[32];
static uint32_t pal[32];             /* RGBA */
static uint32_t starpal[64];
static uint32_t fb[224 * 256];       /* upright screen, RGBA (little-endian ABGR in memory) */
static int16_t abuf[4096];
static int alen;

static CONTEXTMZ80 ctxmain, ctxsnd;
static uint8_t sndlatch;
static int noints, lastirq;
static int framecount, starsblink, blinkcount;
static uint32_t sndcycles;           /* sound CPU cycles, for the AY port B timer */
static uint8_t inputs[3] = {0xff, 0xff, 0xff};

#define MAIN_CYCLES 51200
#define SND_CYCLES 29829
#define SLICES 8
#define RATE 48000

/* ---------------- AY-3-8910 ---------------- */
typedef struct {
    uint8_t reg[16], addr;
    int tcount[3], tout[3];
    int ncount, nout; uint32_t rng;
    int ecount, estep, eholding, eattack, ealt, ehold;
    double frac;
} AY;
static AY ay[2];
static const float ayvol[16] = {0, 0.0106f, 0.015f, 0.0222f, 0.032f, 0.0466f, 0.0665f, 0.108f,
                                0.1288f, 0.2062f, 0.2952f, 0.377f, 0.497f, 0.646f, 0.822f, 1.0f};

static void ay_env_reset(AY *a)
{
    int s = a->reg[13] & 15;
    a->eattack = (s & 4) ? 15 : 0;
    if (!(s & 8)) { a->ehold = 1; a->ealt = a->eattack; }
    else { a->ehold = s & 1; a->ealt = (s & 2) ? 15 : 0; }
    a->estep = 15; a->eholding = 0; a->ecount = 0;
}
static int ay_env_vol(AY *a) { return (a->estep ^ a->eattack) & 15; }

static void ay_write(int n, uint8_t v)
{
    AY *a = &ay[n];
    int r = a->addr & 15;
    a->reg[r] = v;
    if (r == 13) ay_env_reset(a);
}
static uint8_t sound_portB(void)
{
    static const uint8_t timer[10] = {0x00, 0x10, 0x20, 0x30, 0x40, 0x90, 0xa0, 0xb0, 0xa0, 0xd0};
    return timer[(sndcycles % 5120) >> 9];
}
static uint8_t ay_read(int n)
{
    AY *a = &ay[n];
    int r = a->addr & 15;
    if (n == 0 && r == 14) return sndlatch;
    if (n == 0 && r == 15) return sound_portB();
    return a->reg[r];
}
/* one AY tick at clock/8 */
static inline void ay_tick(AY *a)
{
    int c;
    for (c = 0; c < 3; c++) {
        int per = a->reg[c * 2] | ((a->reg[c * 2 + 1] & 15) << 8);
        if (per < 1) per = 1;
        if (++a->tcount[c] >= per) { a->tcount[c] = 0; a->tout[c] ^= 1; }
    }
    {
        int per = (a->reg[6] & 31) * 2;
        if (per < 2) per = 2;
        if (++a->ncount >= per) {
            a->ncount = 0;
            if ((a->rng + 1) & 2) a->nout ^= 1;
            if (a->rng & 1) a->rng ^= 0x24000;
            a->rng >>= 1;
        }
    }
    {
        int per = (a->reg[11] | (a->reg[12] << 8)) * 2;
        if (per < 1) per = 1;
        if (!a->eholding && ++a->ecount >= per) {
            a->ecount = 0;
            if (--a->estep < 0) {
                if (a->ehold) { if (a->ealt) a->eattack ^= 15; a->eholding = 1; a->estep = 0; }
                else { if (a->ealt) a->eattack ^= 15; a->estep = 15; }
            }
        }
    }
}
/* Konami's switchable RC filters, one per channel (set by sound CPU writes to
   0x9000-0x9fff), as pi-VAntAGE models them: R = 1k || 5.1k, C = 0.22 uF
   and/or 0.047 uF; k is the one-pole coefficient at the AY tick rate */
static float fltk[2][3] = {{1, 1, 1}, {1, 1, 1}}, flt[2][3];
static void set_filter(int chip, int ch, int capsel)
{
    double C = 0, Req = 1000.0 * 5100.0 / (1000.0 + 5100.0), x;
    if (capsel & 1) C += 0.220e-6;
    if (capsel & 2) C += 0.047e-6;
    if (C <= 0) { fltk[chip][ch] = 1; return; }
    x = 1.0 / (Req * C * (1789750.0 / 8.0));
    /* 1 - exp(-x), with a series good to well under 1% for these small x */
    fltk[chip][ch] = (float)(x - x * x / 2 + x * x * x / 6 - x * x * x * x / 24);
}
static inline float ay_out(int n)
{
    AY *a = &ay[n];
    float s = 0;
    int c;
    for (c = 0; c < 3; c++) {
        int mix = a->reg[7] >> c;
        int t = (mix & 1) || a->tout[c];
        int nz = (mix & 8) || a->nout;
        float v = 0;
        if (t && nz) {
            int r = a->reg[8 + c];
            v = (r & 16) ? ayvol[ay_env_vol(a)] : ayvol[r & 15];
        }
        flt[n][c] += fltk[n][c] * (v - flt[n][c]);
        s += flt[n][c];
    }
    return s;
}
static float lp1, lp2, dc_x, dc_y;
static void render_audio(int nsamp)
{
    /* clock/8 = 223718.75 Hz ticks, averaged into each output sample */
    const double step = 1789750.0 / 8.0 / RATE;
    int i;
    for (i = 0; i < nsamp && alen < (int)(sizeof abuf / sizeof abuf[0]); i++) {
        float acc = 0; int k = 0;
        ay[0].frac += step;
        while (ay[0].frac >= 1.0) {
            ay[0].frac -= 1.0;
            ay_tick(&ay[0]); ay_tick(&ay[1]);
            acc += ay_out(0) + ay_out(1); k++;
        }
        {
            float s = k ? acc / k : 0;
            /* DC blocker and a gentle cabinet low-pass */
            float y = s - dc_x + 0.995f * dc_y; dc_x = s; dc_y = y;
            lp1 += 0.45f * (y - lp1); lp2 += 0.45f * (lp1 - lp2);
            float o = lp2 * 9000.0f;
            if (o > 32767) o = 32767; if (o < -32768) o = -32768;
            abuf[alen++] = (int16_t)o;
        }
    }
}

/* ---------------- memory and I/O handlers ---------------- */
static void romwrite(UINT32 a, UINT8 v, struct MemoryWriteByte *m) { (void)a; (void)v; (void)m; }
static void filt_w(UINT32 a, UINT8 v, struct MemoryWriteByte *m)
{
    int i; (void)v; (void)m;
    a &= 0xfff;     /* two address bits per channel: the first AY's A-C, then the second's */
    for (i = 0; i < 6; i++) set_filter(i / 3, i % 3, (a >> (i * 2)) & 3);
}
static void sndcmd_w(UINT32 a, UINT8 v, struct MemoryWriteByte *m) { (void)a; (void)m; sndlatch = v; mainmem[0x8200] = v; }
static void sndirq_w(UINT32 a, UINT8 v, struct MemoryWriteByte *m)
{
    (void)a; (void)m;
    v &= 0x08;
    if (!lastirq && v) noints++;
    lastirq = v;
}
static UINT8 in_r(UINT32 a, struct MemoryReadByte *m) { (void)m; return inputs[a - 0x8100]; }

static struct MemoryWriteByte mainW[] = {
    {0x0000, 0x3fff, romwrite, 0},
    {0x8200, 0x8200, sndcmd_w, 0},
    {0x8201, 0x8201, sndirq_w, 0},
    {(UINT32)0xffffffff, (UINT32)0xffffffff, 0, 0}};
static struct MemoryReadByte mainR[] = {
    {0x8100, 0x8102, in_r, 0},
    {(UINT32)0xffffffff, (UINT32)0xffffffff, 0, 0}};
static struct MemoryWriteByte sndW[] = {
    {0x0000, 0x1fff, romwrite, 0},
    {0x9000, 0x9fff, filt_w, 0},
    {(UINT32)0xffffffff, (UINT32)0xffffffff, 0, 0}};
static struct MemoryReadByte sndR[] = {{(UINT32)0xffffffff, (UINT32)0xffffffff, 0, 0}};
static void p10(UINT16 p, UINT8 v, struct z80PortWrite *w) { (void)p; (void)w; ay[1].addr = v; }
static void p20(UINT16 p, UINT8 v, struct z80PortWrite *w) { (void)p; (void)w; ay_write(1, v); }
static void p40(UINT16 p, UINT8 v, struct z80PortWrite *w) { (void)p; (void)w; ay[0].addr = v; }
static void p80(UINT16 p, UINT8 v, struct z80PortWrite *w) { (void)p; (void)w; ay_write(0, v); }
static UINT16 r20(UINT16 p, struct z80PortRead *r) { (void)p; (void)r; return ay_read(1); }
static UINT16 r80(UINT16 p, struct z80PortRead *r) { (void)p; (void)r; return ay_read(0); }
static struct z80PortWrite sndPW[] = {{0x10, 0x10, p10, 0}, {0x20, 0x20, p20, 0}, {0x40, 0x40, p40, 0}, {0x80, 0x80, p80, 0}, {0xffff, 0xffff, 0, 0}};
static struct z80PortRead sndPR[] = {{0x20, 0x20, r20, 0}, {0x80, 0x80, r80, 0}, {0xffff, 0xffff, 0, 0}};
static struct z80PortWrite mainPW[] = {{0xffff, 0xffff, 0, 0}};
static struct z80PortRead mainPR[] = {{0xffff, 0xffff, 0, 0}};

/* ---------------- stars (Galaxian generator, as in pi-VAntAGE) ---------------- */
#define MAX_STARS 252
static struct { int x, y, col; } stars[MAX_STARS];
static int nstars;
static void precalcstars(void)
{
    int generator = 0, x, y;
    nstars = 0;
    for (y = 255; y >= 0; y--)
        for (x = 511; x >= 0; x--) {
            int bit1, bit2;
            generator <<= 1;
            bit1 = (~generator >> 17) & 1;
            bit2 = (generator >> 5) & 1;
            if (bit1 ^ bit2) generator |= 1;
            if (((~generator >> 16) & 1) && (generator & 0xff) == 0xff) {
                int color = (~(generator >> 8)) & 0x3f;
                if (color && nstars < MAX_STARS) { stars[nstars].x = x; stars[nstars].y = y; stars[nstars].col = color; nstars++; }
            }
        }
}
static const struct { int x, y, col; } blinkvals[4] = {{255, 255, 1}, {255, 255, 4}, {4, 255, 255}, {255, 255, 255}};

/* ---------------- tunable display offsets (checked against pi-VAntAGE frames) ---------------- */
int SPR_X0 = -16, SPR_Y0 = 0, BUL_X0 = 0, BUL_Y0 = 0, STAR_X0 = -23, STAR_Y0 = 0, SCROLL_SIGN = 1;

static inline uint32_t rgba(int r, int g, int b) { return 0xff000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r; }
static int vga(int v6) { return v6 * 255 / 63; }
static void makepal(void)
{
    int i;
    for (i = 0; i < 32; i++) {
        int p = prom[i];
        int r = ((p & 1) * 0x21 + ((p >> 1) & 1) * 0x47 + ((p >> 2) & 1) * 0x97) >> 2;
        int g = (((p >> 3) & 1) * 0x21 + ((p >> 4) & 1) * 0x47 + ((p >> 5) & 1) * 0x97) >> 2;
        int b = (((p >> 6) & 1) * 0x4f + ((p >> 7) & 1) * 0xa8) >> 2;
        pal[i] = rgba(vga(r), vga(g), vga(b));
    }
    for (i = 0; i < 64; i++) starpal[i] = i < 32 ? pal[i] : (i == 33 ? rgba(0, 0, vga(12)) : rgba(0, 0, 0));
}

static inline int charpix(int code, int b, int bit)
{
    int o = (code & 255) * 8 + b;
    return (((gfx[o] >> bit) & 1) << 1) | ((gfx[0x800 + o] >> bit) & 1);
}
static inline int sprpix(int code, int sx, int sy)  /* upright pixel of a 16x16 sprite */
{
    static const int yo[16] = {0, 1, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 20, 21, 22, 23};
    int o = (code & 63) * 32 + yo[15 - sx] + (sy >= 8 ? 8 : 0);
    int bit = 7 - (sy & 7);
    return (((gfx[o] >> bit) & 1) << 1) | ((gfx[0x800 + o] >> bit) & 1);
}

static void render(void)
{
    uint8_t *m = mainmem;
    uint32_t bg = m[0x6803] & 1 ? rgba(0, 0, 0x30) : rgba(0, 0, 0);
    int x, y, i;
    for (i = 0; i < 224 * 256; i++) fb[i] = bg;
    if (m[0x6804]) {
        for (i = 0; i < nstars; i++) {
            if (stars[i].x < 288 && stars[i].y < 240 &&
                (stars[i].col & blinkvals[starsblink].col) && (stars[i].y & blinkvals[starsblink].y)) {
                int sx = stars[i].y + STAR_X0, sy = stars[i].x + STAR_Y0;
                if (sx >= 0 && sx < 224 && sy >= 0 && sy < 256) fb[sy * 224 + sx] = starpal[stars[i].col];  /* star colours index the game palette, as in pi-VAntAGE */
            }
        }
    }
    /* tiles: upright row cy is hardware column cy, with its own scroll and palette */
    for (y = 0; y < 256; y++) {
        int cy = y >> 3, sy = y & 7;
        int scroll = m[0x5000 + cy * 2], pl = (m[0x5001 + cy * 2] & 7) * 4;
        for (x = 0; x < 224; x++) {
            int hy = (239 - x + SCROLL_SIGN * scroll) & 255;
            int code = m[0x4800 + (hy >> 3) * 32 + cy];
            int c = charpix(code, hy & 7, 7 - sy);
            if (c) fb[y * 224 + x] = pal[pl + c];
        }
    }
    /* sprites: 8 at 0x5040, drawn in order (as pi-VAntAGE: the highest index is on top) */
    for (i = 0; i < 8; i++) {
        uint8_t *s = &m[0x5040 + i * 4];
        int code = s[1] & 63, fx = s[1] & 0x40, fy = s[1] & 0x80, pl = (s[2] & 7) * 4;
        if (!s[1] || s[0] + 7 <= 8 || s[3] <= 8) continue;   /* as pi-VAntAGE: code byte 0 hides a sprite */
        int ox = s[0] + SPR_X0, oy = s[3] + SPR_Y0, px, py;
        for (py = 0; py < 16; py++)
            for (px = 0; px < 16; px++) {
                int sx = fy ? 15 - px : px, syy = fx ? 15 - py : py;
                int c = sprpix(code, sx, syy);
                int X = ox + px, Y = oy + py;
                if (c && X >= 0 && X < 224 && Y >= 0 && Y < 256) fb[Y * 224 + X] = pal[pl + c];
            }
    }
    /* shells: drawn 2x3, placed as pi-VAntAGE places Exile's */
    for (i = 0; i < 8; i++) {
        int a = m[0x5061 + i * 4], b = m[0x5063 + i * 4], dx, dy;
        int X = a - 16 + BUL_X0, Y = 249 - b + BUL_Y0;
        if (a + 7 == 0 || 249 - b == 0) continue;
        for (dy = -1; dy <= 1; dy++)
            for (dx = 0; dx < 2; dx++) {
                int xx = X + dx, yy = Y + dy;
                if (xx >= 0 && xx < 224 && yy >= 0 && yy < 256) fb[yy * 224 + xx] = pal[3];
            }
    }
}

/* ---------------- public interface ---------------- */
uint8_t *ex_rom_main(void) { return mainmem; }      /* load 0x0000-0x3fff here */
uint8_t *ex_rom_snd(void) { return sndmem; }        /* load 0x0000-0x17ff here */
uint8_t *ex_rom_gfx(void) { return gfx; }
uint8_t *ex_rom_prom(void) { return prom; }
uint32_t *ex_framebuffer(void) { return fb; }
int16_t *ex_audio(void) { return abuf; }
int ex_audio_len(void) { return alen; }
uint8_t *ex_mainmem(void) { return mainmem; }

void ex_reset(void)
{
    memset(mainmem + 0x4000, 0, 0xc000);
    memset(sndmem + 0x2000, 0, 0xe000);
    memset(ay, 0, sizeof ay);
    ay[0].rng = ay[1].rng = 1;
    { int i, c; for (i = 0; i < 2; i++) for (c = 0; c < 3; c++) { fltk[i][c] = 1; flt[i][c] = 0; } }
    noints = lastirq = 0; framecount = 0; starsblink = 0; blinkcount = 0; sndcycles = 0;
    makepal();
    precalcstars();
    memset(&ctxmain, 0, sizeof ctxmain);
    ctxmain.z80Base = mainmem; ctxmain.z80MemRead = mainR; ctxmain.z80MemWrite = mainW;
    ctxmain.z80IoRead = mainPR; ctxmain.z80IoWrite = mainPW;
    mz80SetContext(&ctxmain); mz80reset(); mz80GetContext(&ctxmain);
    memset(&ctxsnd, 0, sizeof ctxsnd);
    ctxsnd.z80Base = sndmem; ctxsnd.z80MemRead = sndR; ctxsnd.z80MemWrite = sndW;
    ctxsnd.z80IoRead = sndPR; ctxsnd.z80IoWrite = sndPW;
    mz80SetContext(&ctxsnd); mz80reset(); mz80GetContext(&ctxsnd);
}

/* bits: 0 left, 1 right, 2 up, 3 down, 4 button 1, 5 button 2, 6 start */
void ex_set_input(int bits)
{
    uint8_t in0 = 0xff, in1 = 0xff, in2 = 0xff;
    if (bits & 1) in0 &= ~0x20;
    if (bits & 2) in0 &= ~0x10;
    if (bits & 16) in0 &= ~0x08;
    if (bits & 32) in0 &= ~0x02;
    if (bits & 64) in1 &= ~0x80;
    if (bits & 4) in2 &= ~0x10;
    if (bits & 8) in2 &= ~0x40;
    inputs[0] = in0; inputs[1] = in1; inputs[2] = in2;
}

/* one video frame: main CPU then sound CPU (as pi-VAntAGE runs them), audio, picture */
void ex_frame(int with_audio)
{
    int s, per = RATE / 60 / SLICES;
    alen = 0;
    mz80SetContext(&ctxmain);
    mz80exec(MAIN_CYCLES);
    if (++blinkcount > 45) { blinkcount = 1; starsblink = (starsblink + 1) & 3; }
    if (mainmem[0x6801]) mz80nmi();
    mz80GetContext(&ctxmain);
    mz80SetContext(&ctxsnd);
    for (s = 0; s < SLICES; s++) {
        if (s == 0 && noints) { mz80int(0xff); noints--; }
        mz80exec(SND_CYCLES / SLICES);
        sndcycles += SND_CYCLES / SLICES;
        if (with_audio) render_audio(per);
    }
    mz80GetContext(&ctxsnd);
    render();
    framecount++;
}
