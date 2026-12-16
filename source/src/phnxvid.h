#ifndef _PHNX_VID_H
#define _PHNX_VID_H

void initphoenix(void);
void clearphoenix(void);
void phoenixint(void);
void phoenixsetpal(pBYTE pIn);
void phoenixupdatescreen(void);
void phoenixdispchars(void);
void phoenixvidw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 phoenixvidr(UINT32 offset, struct MemoryReadByte *mrb);
void phoenixvbankw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 phoenixvidr(UINT32 offset, struct MemoryReadByte *mrb);
UINT8 phnxinp(UINT32 offset, struct MemoryReadByte *mrb);
void phoenixbscrollw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void disppsprite(int x,int y,BYTE value);
UINT8 phoenixvblank(void);
void disppbackchar(int x,int y,int value);
void drawpbackground(void);
void catchall(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
#endif
