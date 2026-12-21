#ifndef _SCRAM_SND_H_
#define _SCRAM_SND_H_

void initscramsnd(void);
void initanteatersnd(void);
void scramfiltw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void scramsoundtrig(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void scramsndirq(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
int scramsndlatchr(void);
int scramble_portB_r(void);
void scrampre(void);
void inittriplepsnd(void);
void initcalipsosnd(void);
void initgyrosnd(void);
void pooyansndirq(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void hotshocksndirq(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

#endif
