#ifndef _PAC_SND_H
#define _PAD_SND_H

void pacreset(void);
void pacfruit(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void paclevel(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void mpaclevel(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void paceat(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void paccoin(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void pacghoststate(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void pacsoundtrig(void);
void pacdeath(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void mspacfruit(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

#endif
