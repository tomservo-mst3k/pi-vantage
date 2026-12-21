#ifndef _1943_VID_H_
#define _1943_VID_H_

typedef struct _1943spriteTAG
{
   int x;
   int y;
   int spr;
   int color;
} _1943SPRITE;



void _1943int(void);
void init1943(void);
void clear1943(void);
void _1943decodegfx(pBYTE pIn,int nType);
void _1943setpal(pBYTE pIn);
void update1943scr(void);
void _1943bank(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 _1943prot(UINT32 offset,struct MemoryReadByte * mrb);

void disp1943tile(pBYTE pDest,int x,int y,int value,BYTE col,int flipx,int flipy,int lkup,int blnkval);
void copy1943backs(int bity1,int bity2,int bitx2,int b1,int b2,int obj);
void clear1943planes(void);
#endif
