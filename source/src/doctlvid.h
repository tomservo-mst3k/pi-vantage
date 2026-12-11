#ifndef _DOCASTLE_VID_H_
#define _DOCASTLE_VID_H_

typedef struct docastleoverTAG
{
   int x;
   int y;
   int code;
   int col;
} DOCASTLEOVER;

void initdocastle(void);
void initjjack(void);
void docastleupdscreen(void);

void docastleinitvid(void);
void jjackinitvid(void);
void docastleint(void);
void cleardocastle(void);
void docastlesetpal(pBYTE pIn);

UINT8 docastlemir(UINT32 offset,struct MemoryReadByte * mrb);
UINT8 docastlemir2(UINT32 offset,struct MemoryReadByte * mrb);
UINT8 docastlesharedr(UINT32 offset,struct MemoryReadByte * mrb);
UINT8 docastlesharedr1(UINT32 offset,struct MemoryReadByte * mrb);
void docastlesharedw(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb);
void docastlesharedw1(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb);
void docastlenmi(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb);
UINT8 docin1(void);

UINT8 docastle_flipscreen_off_r(UINT32 offset,struct MemoryReadByte * mrb);
UINT8 docastle_flipscreen_on_r(UINT32 offset,struct MemoryReadByte * mrb);
void docastle_flipscreen_off_w(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb);
void docastle_flipscreen_on_w(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb);
void flipdocastle(void);

#endif
