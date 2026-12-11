#ifndef _PENGO_VID_H_
#define _PENGO_VID_H_

void pengoint(void);
void initpengo2u(void);
void pengosetpal(pBYTE pIn);
void pengogfxbankw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

#endif
