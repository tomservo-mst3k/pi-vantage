/* Native test: run the web machine and compare frames with pi-VAntAGE's dumps. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
uint8_t *ex_rom_main(void); uint8_t *ex_rom_snd(void); uint8_t *ex_rom_gfx(void); uint8_t *ex_rom_prom(void);
uint32_t *ex_framebuffer(void); void ex_reset(void); void ex_frame(int); void ex_set_input(int);
int16_t *ex_audio(void); int ex_audio_len(void);
extern int SPR_X0, SPR_Y0, BUL_X0, BUL_Y0, STAR_X0, STAR_Y0, SCROLL_SIGN;

static void load(const char *dir, const char *n, uint8_t *dst, int len)
{
    char p[512]; snprintf(p, sizeof p, "%s/%s", dir, n);
    FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); }
    if (fread(dst, 1, len, f) != (size_t)len) { fprintf(stderr, "short %s\n", p); exit(1); }
    fclose(f);
}
static int readppm(const char *p, uint8_t *rgb)
{
    FILE *f = fopen(p, "rb"); int w, h, mx; if (!f) return 0;
    if (fscanf(f, "P6 %d %d %d", &w, &h, &mx) != 3) { fclose(f); return 0; }
    fgetc(f); if (fread(rgb, 1, w * h * 3, f) != (size_t)(w * h * 3)) { fclose(f); return 0; } fclose(f); return w == 224 && h == 256;
}
static void writeppm(const char *p)
{
    FILE *f = fopen(p, "wb"); uint32_t *fb = ex_framebuffer(); int i;
    fprintf(f, "P6\n224 256\n255\n");
    for (i = 0; i < 224 * 256; i++) { fputc(fb[i] & 255, f); fputc((fb[i] >> 8) & 255, f); fputc((fb[i] >> 16) & 255, f); }
    fclose(f);
}
/* script: "frame:bits:len,..." like VANTAGE_SCRIPT but with our input bits */
int main(int argc, char **argv)
{
    const char *romdir = argv[1], *refdir = argv[2]; int nframes = atoi(argv[3]);
    const char *outdir = argc > 4 ? argv[4] : 0;
    const char *script = getenv("EX_SCRIPT");
    int ev[256][3], nev = 0, i, f;
    static const char *mn[8] = {"ex2d.bin", "ex2e.bin", "ex2f.bin", "ex2h.bin", "ex2j.bin", "ex2l.bin", "ex2m.bin", "ex2p.bin"};
    static const char *sn[3] = {"ex5c.bin", "ex5d.bin", "ex5e.bin"};
    for (i = 0; i < 8; i++) load(romdir, mn[i], ex_rom_main() + i * 0x800, 0x800);
    for (i = 0; i < 3; i++) load(romdir, sn[i], ex_rom_snd() + i * 0x800, 0x800);
    load(romdir, "ex5f.bin", ex_rom_gfx(), 0x800); load(romdir, "ex5h.bin", ex_rom_gfx() + 0x800, 0x800);
    load(romdir, "exile.clr", ex_rom_prom(), 32);
    if (getenv("EX_OFF")) sscanf(getenv("EX_OFF"), "%d,%d,%d,%d,%d,%d,%d", &SPR_X0, &SPR_Y0, &BUL_X0, &BUL_Y0, &STAR_X0, &STAR_Y0, &SCROLL_SIGN);
    if (script) {
        char buf[4096]; char *t, *sv; strncpy(buf, script, sizeof buf - 1);
        for (t = strtok_r(buf, ",", &sv); t && nev < 256; t = strtok_r(0, ",", &sv))
            if (sscanf(t, "%d:%d:%d", &ev[nev][0], &ev[nev][1], &ev[nev][2]) == 3) nev++;
    }
    ex_reset();
    long tot = 0, cnt = 0, worst = 0; int worstf = -1;
    static uint8_t ref[224 * 256 * 3];
    for (f = 1; f <= nframes; f++) {
        int bits = 0;
        for (i = 0; i < nev; i++) if (f >= ev[i][0] && f < ev[i][0] + ev[i][2]) bits |= ev[i][1];
        ex_set_input(bits);
        ex_frame(0);
        char p[512]; snprintf(p, sizeof p, "%s/frame%05d.ppm", refdir, f);
        if (refdir[0] != '-' && readppm(p, ref)) {
            uint32_t *fb = ex_framebuffer(); long d = 0;
            for (i = 0; i < 224 * 256; i++) {
                int r = fb[i] & 255, g = (fb[i] >> 8) & 255, b = (fb[i] >> 16) & 255;
                if (r != ref[i * 3] || g != ref[i * 3 + 1] || b != ref[i * 3 + 2]) d++;
            }
            tot += d; cnt++; if (d > worst) { worst = d; worstf = f; }
        }
        if (outdir) { snprintf(p, sizeof p, "%s/frame%05d.ppm", outdir, f); writeppm(p); }
    }
    printf("compared %ld frames, mean %.1f differing pixels, worst %ld at frame %d\n", cnt, cnt ? (double)tot / cnt : 0, worst, worstf);
    return 0;
}
