#ifndef _1942_SND_H_
#define _1942_SND_H_

void _1942sndinit(void);
void _1942sndint(void);
UINT8 _1942latchread(UINT32 offset, struct MemoryReadByte *mrb);


#endif
