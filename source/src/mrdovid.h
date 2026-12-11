#ifndef _MRDO_VID_H_
#define _MRDO_VID_H_

void initmrdo(void);
void clearmrdo(void);
void mrdosetpal(pBYTE pIn);
void mrdoupdatescreen(void);
void mrdoreset(void);

void mrdoscroll(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);


UINT8 mrdoprot(UINT32 offset, struct MemoryReadByte *mrb);

#endif
