#ifndef _LADYBUG_VID_H_
#define _LADYBUG_VID_H_

void ladybugint(void);
void initladybug(void);
void ladybugupdscreen(void);
void ladybugsetpal(pBYTE pIn);

void ladybugreset(void);
void clearladybug(void);
UINT8 ladybugnop(UINT32 offset, struct MemoryReadByte * mrb);
UINT8 ladybugvb(UINT32 offset, struct MemoryReadByte * mrb);


UINT8 ladybugdsw1(UINT32 offset, struct MemoryReadByte * mrb);
UINT8 ladybugdsw2(UINT32 offset, struct MemoryReadByte * mrb);
UINT8 ladybugff(UINT32 offset, struct MemoryReadByte * mrb);

#endif
