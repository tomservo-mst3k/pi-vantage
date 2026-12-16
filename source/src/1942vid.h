#ifndef _1942_VID_H_
#define _1942_VID_H_

void _1942int(void);
void init1942(void);
void clear1942(void);
void _1942setpal(pBYTE pIn);
void update1942scr(void);
void _1942bank(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void disptile(int x,int y,int value,int flipx,int flipy,int col);
void disp1942sprite(int x,int y,pBYTE pIn,int col);
UINT8 _1942bankread(UINT32 offset, struct MemoryReadByte *mrb);
void _1942flip(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

#endif
