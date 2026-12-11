#ifndef _PHNX_BRD_H_
#define _PHNX_BRD_H_

ROMSTRUCT phoenixcode[]=
{
   {"ic45",0x0000,0x0800,0x0000},
   {"ic46",0x0800,0x0800,0x0000},
   {"ic47",0x1000,0x0800,0x0000},
   {"ic48",0x1800,0x0800,0x0000},
   {"ic49",0x2000,0x0800,0x0000},
   {"ic50",0x2800,0x0800,0x0000},
   {"ic51",0x3000,0x0800,0x0000},
   {"ic52",0x3800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT phoenixgfx[]=
{
   {"ic23",0x0000,0x0800,0x0000},
   {"ic24",0x0800,0x0800,0x0000},
   {"ic39",0x1000,0x0800,0x0000},
   {"ic40",0x1800,0x0800,0x0000},
   {"",0,0,0}
};


ROMSTRUCT phoenixcol[]=
{
   {"ic40_b.bin",0x0000,0x0100,0x0000},
   {"ic41_a.bin",0x0100,0x0100,0x0000},
   {"",0,0,0}
};


INPUTS phoenixinputs[]=
{

   {K_COIN1,0x10001,0x01,0,0},
   {K_PL1_START,0x10001,0x02,0,0},
   {K_PL2_START,0x10001,0x04,0,0},
   {K_NO_MATCH,0x10001,0x08,0,0},
   {K_PL1_B1,0x10001,0x10,0,0},
   {K_PL1_RIGHT,0x10001,0x20,0,0},
   {K_PL1_LEFT,0x10001,0x40,0,0},
   {K_PL1_B2,0x10001,0x80,0,0},

   {K_COIN1,0x10002,0x01,0,0},
   {K_PL1_START,0x10002,0x02,0,0},
   {K_PL2_START,0x10002,0x04,0,0},
   {K_NO_MATCH,0x10002,0x08,0,0},
   {K_PL2_B1,0x10002,0x10,0,0},
   {K_PL2_RIGHT,0x10002,0x20,0,0},
   {K_PL2_LEFT,0x10002,0x40,0,0},
   {K_PL2_B2,0x10002,0x80,0,0},

   {-1,-1,0,0,0}
};

//layout of chars
SPRLAYOUT phxclayout={16,256,2,{0,256*8*8},{0,1,2,3,4,5,6,7},{0,1,2,3,4,5,6,7},8};

GFXDETAILS phnxgfxs[]=
{
   {0,0,8,8,&phxclayout,0,TYPE_CHAR},
   {0x1000,256,8,8,&phxclayout,1,TYPE_CHAR},
   {-1,0,0,0,0,0,0}
};

#define PHNXDIPS \
   { \
   {1,0,0,phoenixvblank,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1},{"5",0,2},{"6",0,3} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"3000",0,0},{"4000",0,4},{"5000",0,8},{"6000",0,0x0c} \
            } \
         }, \
         {DIP_CREDIT,0,0, \
            { \
               {DIP_1C_1C,0,0},{DIP_2C_1C,0,0x10} \
            } \
         }, \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,1} \
            } \
         } \
      } \
   } \
   }

#endif
