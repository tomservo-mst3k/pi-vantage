/* vt_platform.h - SDL2 platform layer for VAntAGE on Linux / Raspberry Pi */
#ifndef _VT_PLATFORM_H_
#define _VT_PLATFORM_H_

/* video */
int  vt_video_init(void);
void vt_video_shutdown(void);
void vt_present(const unsigned char *src, int xsize, int ysize);
void vt_set_title(const char *t);
extern unsigned char vt_dac[256][3];
extern volatile int vt_dac_dirty;
extern int vt_overscan;
extern int vt_bordercol;

/* settings read from vantage.cfg [pi] keys or the command line */
extern int vt_fullscreen;      /* 1 = fullscreen (default on Pi) */
extern int vt_intscale;        /* 1 = integer scaling only        */
extern int vt_aspect;          /* 0 square pixels, 1 arcade 4:3   */
extern int vt_smooth;          /* 1 = bilinear filtering          */
extern int vt_rotate_display;  /* extra display rotation 0/90/180/270 */
extern int vt_headless;        /* testing: no window, frame dumps */
extern int vt_maxframes;       /* testing: exit after N frames    */
extern int vt_dumpframes;      /* testing: dump every Nth frame   */
extern char vt_dumppath[256];

/* input */
void vt_pump_events(void);
int  vt_quit_requested(void);
void vt_input_init(void);
void vt_input_shutdown(void);
int  vt_scancode_from_sdl(int sdl_scancode);
extern int vt_script_frames;   /* testing: scripted key presses */
void vt_script_tick(int frame);

/* audio */
extern int vt_audio_ok;

#endif
