#ifndef _FROG_VID_H_
#define _FROG_VID_H_

void frogint(void);
void initfrog(void);
void clearfrog(void);
void frogdecodegfx(pBYTE pIn,int nType);
void frogsetpal(pBYTE pIn);
void updatefrogscreen(void);
void dispfrogchar(int x,int y,BYTE value,BYTE col);
void frogclear(void);

#endif
