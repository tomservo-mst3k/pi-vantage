#ifndef _SCOBR_VID_H_
#define _SCOBR_VID_H_


void initscobra(void);
void initrescue(void);
void scobraupdatescreen(void);
void rescueupdatescreen(void);
void rescueint(void);
void rescuedecodegfx(pBYTE pIn,int nType);
void setrescuepal(pBYTE pIn);
void scobraint(void);
void scobravw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void rescuevw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void inithustler(void);
void hustlerupdatescreen(void);
void initsuperbon(void);
void anteaterdecodegfx(pBYTE pIn,int nType);
void losttombdecodegfx(pBYTE pIn,int nType);
void calipsoupdatescreen(void);
static int bit(int i,int n);

#endif
