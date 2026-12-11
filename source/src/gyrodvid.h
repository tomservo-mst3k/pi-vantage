#ifndef _GYRODINE_VID_H_
#define _GYRODINE_VID_H_

void initgyro(void);
void cleargyro(void);
void gyroint(void);
void gyroint2(void);
void gyrointenable(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void gyrosharew(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 gyrosharer(UINT32 offset, struct MemoryReadByte *mrb);
void gyroupdatescreen(void);

UINT8 gyrosram(UINT32 offset, struct MemoryReadByte *mrb);
void gyroflipscreen(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void gyrosubcontrol(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void setgyropal(pBYTE pIn);

void gyropre(void);
void gyropost(void);


#endif
