#ifndef _DK_VID_H_
#define _DK_VID_H_

void initdk(void);
void cleardk(void);
void dkint(void);
void dkupdatescreen(void);
void dkjrupdatescreen(void);
void dkgenupdatescreen(void);
void dkpbankwrite(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkdecodegfx(pBYTE pIn,int nType);
void dksetpal(pBYTE pIn);
void dispdkchar(pBYTE pPos,int value,int col);
void dispdksprite(int x,int y,int value,int flipx,int flipy,int col);
UINT8 dkinp2(UINT32 offset, struct MemoryReadByte *mrb);
#endif
