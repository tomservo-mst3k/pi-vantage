#ifndef _MCRST_BRD_H_
#define _MCRST_BRD_H_


ROMSTRUCT mcrstcode[]=
{
   {"mc1",0x0000,0x0800,0x0000},
   {"mc2",0x0800,0x0800,0x0000},
   {"mc3",0x1000,0x0800,0x0000},
   {"mc4",0x1800,0x0800,0x0000},
   {"mc5",0x2000,0x0800,0x0000},
   {"mc6",0x2800,0x0800,0x0000},
   {"mc7",0x3000,0x0800,0x0000},
   {"mc8",0x3800,0x0800,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT mcrstgfx[]=
{
   {"mcs_b",0x0000,0x0800,0x0000},
   {"mcs_d",0x0800,0x0800,0x0000},
   {"mcs_a",0x1000,0x0800,0x0000},
   {"mcs_c",0x1800,0x0800,0x0000},
   {"",0,0,0x0000}
};


ROMSTRUCT mcrstcol[]=
{
   {"l06_prom.bin",0x0000,0x0020,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT moonqsrcode[]=
{
   {"mq1",0x0000,0x0800,0x0000},
   {"mq2",0x0800,0x0800,0x0000},
   {"mq3",0x1000,0x0800,0x0000},
   {"mq4",0x1800,0x0800,0x0000},
   {"mq5",0x2000,0x0800,0x0000},
   {"mq6",0x2800,0x0800,0x0000},
   {"mq7",0x3000,0x0800,0x0000},
   {"mq8",0x3800,0x0800,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT moonqsrgfx[]=
{
   {"mqb",0x0000,0x0800,0x0000},
   {"mqd",0x0800,0x0800,0x0000},
   {"mqa",0x1000,0x0800,0x0000},
   {"mqc",0x1800,0x0800,0x0000},
   {"",0,0,0x0000}
};


ROMSTRUCT moonqsrcol[]=
{
   {"vid_e6.bin",0x0000,0x0020,0x0000},
   {"",0,0,0x0000}
};


ROMSTRUCT checkmancode[]=
{
   {"cm1",0x0000,0x0800,0x0000},
   {"cm2",0x0800,0x0800,0x0000},
   {"cm3",0x1000,0x0800,0x0000},
   {"cm4",0x1800,0x0800,0x0000},
   {"cm5",0x2000,0x0800,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT checkmangfx[]=
{
   {"cm11",0x0000,0x0800,0x0000},
   {"cm11",0x0800,0x0800,0x0000},
   {"cm9",0x1000,0x0800,0x0000},
   {"cm9",0x1800,0x0800,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT checkmancol[]=
{
   {"checkman.clr",0x0000,0x0020,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT checkmansndcode[]=
{
   {"cm13",0x0000,0x0800,0x0000},
   {"cm14",0x0800,0x0800,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT skybasecode[]=
{
   {"skybase.9a",0x0000,0x1000,0x0000},
   {"skybase.8a",0x1000,0x1000,0x0000},
   {"skybase.7a",0x2000,0x1000,0x0000},
   {"skybase.6a",0x3000,0x1000,0x0000},
   {"skybase.5a",0x4000,0x1000,0x0000},
   {"skybase.4a",0x5000,0x1000,0x0000},
   {"",0,0,0x0000}
};

ROMSTRUCT skybasegfx[]=
{
   {"skybase.7t",0x0000,0x1000,0x0000},
   {"skybase.8t",0x1000,0x1000,0x0000},
   {"skybase.10t",0x2000,0x1000,0x0000},
   {"skybase.9t",0x3000,0x1000,0x0000},
   {"",0,0,0x0000}
};


ROMSTRUCT skybasecol[]=
{
   {"82s123.bpr",0x0000,0x0020,0x0000},
   {"",0,0,0x0000}
};




INPUTS mcrstinputs[]=
{
   {K_COIN1,0xa000,0x01,128,0},
   {K_COIN2,0xa000,0x02,128,0},
   {K_PL1_LEFT,0xa000,0x04,128,0},
   {K_PL1_RIGHT,0xa000,0x08,128,0},
   {K_PL1_B1,0xa000,0x10,128,0},
   {K_COIN3,0xa000,0x80,128,0},

   {K_PL1_START,0xa800,0x01,128,0},
   {K_PL2_START,0xa800,0x02,128,0},
   {K_PL2_LEFT,0xa800,0x04,128,0},
   {K_PL2_RIGHT,0xa800,0x08,128,0},
   {K_PL2_B1,0xa800,0x10,128,0},

   {-1,-1,0,0,0}
};

INPUTS checkmaninputs[]=
{

   {K_COIN2,0xa000,0x01,128,0},
   {K_COIN1,0xa000,0x02,128,0},
   {K_PL1_LEFT,0xa000,0x04,128,0},
   {K_PL1_RIGHT,0xa000,0x08,128,0},
   {K_PL2_B2,0xa000,0x10,128,0},
   {K_PL1_DOWN,0xa000,0x20,128,0},
   {K_PL2_UP,0xa000,0x40,128,0},
   {K_PL1_UP,0xa000,0x80,128,0},

   {K_PL1_START,0xa800,0x01,128,0},
   {K_PL2_START,0xa800,0x02,128,0},
   {K_PL2_LEFT,0xa800,0x04,128,0},
   {K_PL2_RIGHT,0xa800,0x08,128,0},
   {K_PL2_B1,0xa800,0x10,128,0},
   {K_PL2_DOWN,0xa800,0x20,128,0},

   {K_PL1_B1,0xa800,0x01,128,KEY_ON_ONLY},
   {K_PL1_B2,0xa800,0x02,128,KEY_ON_ONLY},

   {-1,-1,0,0,0}
};

INPUTS skybaseinputs[]=
{
   {K_COIN1,0xa000,0x01,128,0},
   {K_NO_MATCH,0xa000,0x02,128,0},
   {K_PL1_LEFT,0xa000,0x04,128,0},
   {K_PL1_RIGHT,0xa000,0x08,128,0},
   {K_PL1_B1,0xa000,0x10,128,0},
   {K_COIN3,0xa000,0x80,128,0},

   {K_PL1_START,0xa800,0x01,128,0},
   {K_PL2_START,0xa800,0x02,128,0},
   {K_PL2_LEFT,0xa800,0x04,128,0},
   {K_PL2_RIGHT,0xa800,0x08,128,0},
   {K_PL2_B1,0xa800,0x10,128,0},
//coinage DIP

// coinage DIP2?
   {K_PL1_B2,0xb000,0x40,128,0},
   {K_PL1_B2,0xb000,0x80,128,0},


   {-1,-1,0,0,0}
};
// INPUTS moonqsrinputs[]= mcrstinputs


//layout of chars
SPRLAYOUT mcclayout={16,512,2,{512*8*8,0},{7,6,5,4,3,2,1,0},{0,1,2,3,4,5,6,7},8};

//layout of sprites
SPRLAYOUT mcslayout={16,128,2,{512*8*8,0},
   {7,6,5,4,3,2,1,0,8*8+7,8*8+6,8*8+5,8*8+4,8*8+3,8*8+2,8*8+1,8*8},
   {0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23},32};

GFXDETAILS mcgfxs[]=
{
   {0,0,8,8,&mcclayout,-1,TYPE_CHAR},
   {0,0,16,16,&mcslayout,-1,TYPE_SPR},
   {-1,0,0,0,0,0,0}
};

#define MCRSTDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,0,0, \
            { \
               {"3000",0,0},{"5000",0,0x40} \
            } \
         }, \
         {"Language",0x80,0, \
            { \
               {"Japanese",0,0},{"English",0,0x80} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_COINA,0,0, \
            { \
               {DIP_1C_1C,0,0},{DIP_2C_1C,0,1}, \
               {DIP_3C_1C,0,2},{DIP_4C_1C,0,3} \
            } \
         }, \
         {DIP_COINB,0,0, \
            { \
               {DIP_1C_1C,0,0},{DIP_1C_2C,0,4}, \
               {DIP_1C_3C,0,8},{DIP_FREE,0,0x0c} \
            } \
         } \
      } \
   }, \
   {3,0,0,0,0, \
      { \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,0x20} \
            } \
         } \
      } \
   } \
   }

#define MOONQSRDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,0,0, \
            { \
               {"3000",0,0},{"5000",0,0x40} \
            } \
         }, \
         {"Language",0x80,0, \
            { \
               {"Japanese",0,0},{"English",0,0x80} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_COINA,0,0, \
            { \
               {DIP_1C_1C,0,0},{DIP_2C_1C,0,1}, \
               {DIP_3C_1C,0,2},{DIP_4C_1C,0,3} \
            } \
         }, \
         {DIP_COINB,0,0, \
            { \
               {DIP_1C_1C,0,0},{DIP_1C_2C,0,4}, \
               {DIP_1C_3C,0,8},{DIP_FREE,0,0x0c} \
            } \
         } \
      } \
   }, \
   {3,0,0,0,0, \
      { \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,0x20} \
            } \
         } \
      } \
   }, \
   {4,0,0,0,0, \
      { \
         {DIP_DIFFICULTY,0,0, \
            { \
               {DIP_EASY,0,0},{DIP_MEDIUM,0,0x20},{DIP_HARD,0,0x80},{DIP_HARDEST,0,0xc0} \
            } \
         } \
      } \
   } \
   }

#define CHECKMANDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_CREDIT,0,0, \
            { \
               {"A 1/1 B 1/6",0,0},{"A 2/1 B 1/3",0,0x40}, \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,0x80} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1},{"5",0,2},{"6",0,3} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"100000",0,0},{"200000",0,4} \
            } \
         }, \
         {"Level Increase",0,0, \
            { \
               {"3",0,8},{"5",0,0} \
            } \
         } \
      } \
   } \
   }

#define SKYBASEDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,0x01},{"5",0,0x02},{"Infinite (Cheat)",0,0x03} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"10000",0,0},{"15000",0,0x04},{"20000",0,0x08},{"None",0,0x0c} \
            } \
         }, \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CREDIT,0,0, \
            { \
               {"1Coin/1Credit (2 to start)",0,0x80},{DIP_1C_1C,0,0}, \
               {DIP_1C_2C,0,0x40},{DIP_FREE,0,0xc0} \
            } \
         }, \
      } \
   }, \
   {3,0,0,0,0, \
{} \
   } \
   }

#endif
