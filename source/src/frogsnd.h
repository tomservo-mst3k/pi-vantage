#ifndef _FROG_SND_H_
#define _FROG_SND_H_

void initfrogsnd(void);
int frogger_portB_r(void);
void froggerfiltw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
#endif
