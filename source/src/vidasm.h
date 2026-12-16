#ifndef _VID_ASM_H_
#define _VID_ASM_H_

void fastcopy(pBYTE pDest,pBYTE pSrc,int len);
void sprblit(int x,int y,int value,int col,int flipx,int flipy);
void sprblitlk(int x,int y,int value,int col,int flipx,int flipy,int lkup,int colshift,int behind);
void charblitlk(int x,int y,int value,int col,int lkup,int colshift);
void charblitlktmp(pBYTE pDest,int x,int y,int value,int col,int lkup,int colshift);
void charblitlktrans(int x,int y,int value,int col,int lkup,int colshift);
#endif
