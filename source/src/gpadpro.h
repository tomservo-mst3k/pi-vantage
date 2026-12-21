#ifndef _GPAD_PRO_H_
#define _GPAD_PRO_H_

#define GPP_UP       0x10
#define GPP_DOWN     0x08
#define GPP_LEFT     0x02
#define GPP_RIGHT    0x04
#define GPP_L1       0x20
#define GPP_R1       0x40
#define GPP_RED      0x80
#define GPP_YELLOW   0x100
#define GPP_GREEN    0x200
#define GPP_L2       0x400
#define GPP_BLUE     0x800
#define GPP_R2       0x1000
#define GPP_START    0x2000
#define GPP_SELECT   0x4000

int checkgpp(void);
int readgpp(int pad_num);


#endif
