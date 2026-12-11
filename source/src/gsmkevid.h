#ifndef _GUNSMOKE_VID_H_
#define _GUNSMOKE_VID_H_



void gsmokeint(void);
void initgsmoke(void);
void cleargsmoke(void);
void gsmokedecodegfx(pBYTE pIn,int nType);
void gsmokesetpal(pBYTE pIn);
void updategsmokescr(void);
void gsmokebank(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 gsmokeprot(UINT32 offset,struct MemoryReadByte * mrb);
void copygsmokebacks(int bity2,int bitx2,int b2,int obj);
void cleargsmokeplanes(void);

#endif
