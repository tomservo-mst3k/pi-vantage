#ifndef _BJ_SND_H_
#define _BJ_SND_H_

void initbjsnd(void);
void bjsndint(void);
UINT8 bjsndread(UINT32 offset, struct MemoryReadByte *mrb);

#endif
