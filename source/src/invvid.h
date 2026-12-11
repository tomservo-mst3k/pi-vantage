#ifndef _INV_VID_H_
#define _INV_VID_H_

#define COLVAL 55

void invupdatescreen(void);
void invscrclear(void);

void initinv(void);
void initlr(void);
void initir(void);
void stripe(int spos,int width,int col);
void clearinv(void);
void invint(void);
void invsetpal(pBYTE pIn);
void invflipw(int value);


void invvidw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void invportw0(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void invportw2(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void invportw3(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void invportw4(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void invportw5(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
void invportw6(UINT16 offset, UINT8 value, struct z80PortWrite *zpw);
UINT16 invrvportr0(UINT16 offset, struct z80PortRead *zpr);
UINT16 invportr0(UINT16 offset, struct z80PortRead *zpr);
UINT16 invportr1(UINT16 offset, struct z80PortRead *zpr);
UINT16 invportr3(UINT16 offset, struct z80PortRead *zpr);

UINT8 inv2plin(void);

void intspacephinv(void);
#endif
