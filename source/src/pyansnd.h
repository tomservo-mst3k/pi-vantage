#ifndef _PYAN_SND_H_
#define _PYAN_SND_H_

void initpyansnd(void);
UINT8 pyanAY8910_read_port_0_r(UINT32 offset, struct MemoryReadByte *mrb);
UINT8 pyanAY8910_read_port_1_r(UINT32 offset, struct MemoryReadByte *mrb);

#endif
