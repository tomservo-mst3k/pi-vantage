#ifndef _MCRST_VID_H_
#define _MCRST_VID_H_

void initmcrst(void);
void clearmcrst(void);
void mcrstint(void);
void updatemcrstscreen(void);
void mcrstdecode(void);
void moongfxextw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

void initmoonqsr(void);

#endif
