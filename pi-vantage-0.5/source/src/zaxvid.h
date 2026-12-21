#ifndef _ZAX_VID_H_
#define _ZAX_VID_H_

void zaxint(void);
void initzax(void);
void clearzax(void);

void zaxdecodegfx(pBYTE pIn,int nType);
void zaxsetpal(pBYTE pIn);
void updatezaxscreen(void);
void dispzaxchar(int x,int y,int value,int col);
void dispzaxspr(int x,int y,int value,int col);
void drawzaxback(int off);
void precalczaxback(void);
void szaxxon_decode(void);
void initszax(void);

#endif
