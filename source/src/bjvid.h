#ifndef _BJ_VID_H_
#define _BJ_VID_H_

typedef struct bjpaletteTAG
{
   BYTE r;
   BYTE g;
   BYTE b;
   BYTE dirty;
} BJPALETTE;

void bjpalupd(void);
void bjint(void);
void initbj(void);
void clearbj(void);
void bjdecodegfx(pBYTE pIn,int nType);
void bjsetpal(pBYTE pIn);
void bjupdatescreen(void);
void dispbjtile(int x,int y,int value,int col,int flpx,int flpy);
void dispbjsprite(int x,int y,int value,int col,int big);
void bjpalwrite(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 readbjp1(UINT32 offset, struct MemoryReadByte *mrb);

#endif
