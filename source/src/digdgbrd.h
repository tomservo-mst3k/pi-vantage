#ifndef _DIGDUG_BRD_H_
#define _DIGDUG_BRD_H_


ROMSTRUCT digdugcode[]=
{
   {"dd1a.1",0x0000,0x1000,0x0000},
   {"dd1a.2",0x1000,0x1000,0x0000},
   {"dd1a.3",0x2000,0x1000,0x0000},
   {"dd1a.4",0x3000,0x1000,0x0000},
   {"",0,0,0}
};


ROMSTRUCT digdugcode2[]=
{
   {"dd1a.5",0x0000,0x1000,0x0000},
   {"dd1a.6",0x1000,0x1000,0x0000},
   {"",0,0,0}
};


ROMSTRUCT digdugcode3[]=
{
   {"dd1.7",0x0000,0x1000,0x0000},
   {"",0,0,0}
};



ROMSTRUCT digduggfx[]=
{
   {"dd1.9",0x0000,0x0800,0x0000},

   {"dd1.15",0x0800,0x1000,0x0000},
   {"dd1.14",0x1800,0x1000,0x0000},
   {"dd1.13",0x2800,0x1000,0x0000},
   {"dd1.12",0x3800,0x1000,0x0000},
   {"dd1.11",0x4800,0x1000,0x0000},

   {"dd1.10b",0x5800,0x1000,0x0000},
   {"",0,0,0}
};


ROMSTRUCT digdugcol[]=
{
   {"136007.113",0x0000,0x0020,0x0000},
   {"136007.111",0x0020,0x0100,0x0000},
   {"136007.112",0x0120,0x0100,0x0000},
   {"",0,0,0}
};

ROMSTRUCT digdugsound[]=
{
   {"136007.110",0x0000,0x0100,0x0000},
//   {"136007.109",0x0000,0x0100,0x0000},
   {"",0,0,0}
};

//layout of chars
SPRLAYOUT digdugclayout={32,128,1,{0},{7,6,4,3,2,1,0},{0,1,2,3,4,5,6,7},8};
SPRLAYOUT digdugclayout2={32,256,2,{0,4},{64,65,66,67,0,1,2,3},{0,1,2,3,4,5,6,7},16};
//layout of sprites
SPRLAYOUT digdugslayout={32,256,2,{0,4},
	{ 0, 1, 2, 3, 8*8, 8*8+1, 8*8+2, 8*8+3, 16*8+0, 16*8+1, 16*8+2, 16*8+3,
			24*8+0, 24*8+1, 24*8+2, 24*8+3 },
   { 0, 1, 2, 3, 4, 5, 6, 7,
         32, 33, 34, 35, 36, 37, 38, 39 },64};

GFXDETAILS digduggfxs[]=
{
   {0,0,8,8,&digdugclayout,0,TYPE_CHAR},
   {0x800,0,16,16,&digdugslayout,1,TYPE_SPR},
   {0x4800,128,8,8,&digdugclayout2,0,TYPE_CHAR},
   {-1,0,0,0,0,0,0}
};

#define DIGDUGDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_CREDIT,0x07,0, \
            { \
               {DIP_4C_1C,0,0x04},{DIP_3C_1C,0,0x02},{DIP_2C_1C,0,0x06}, \
               {DIP_1C_1C,0,0x07},{DIP_2C_3C,0,0x01},{DIP_1C_2C,0,0x03}, \
               {DIP_2C_3C,0,0x01},{DIP_1C_3C,0,0x05},{DIP_FREE,0,0x00} \
            } \
         }, \
         {DIP_BONUS,0x38,0, \
            { \
               {"20K 60K 60K",0,0x20},{"20K 60K",0,0x19},{"20K 70K 70K",0,0x10}, \
               {"20K 80K 80K",0,0x30},{"30K 80K",0,0x38},{"30K 100K 100K",0,0x08}, \
               {"30K 120K 120K",0,0x28},{"None",0,0x00} \
            } \
         }, \
         {DIP_LIVES,0x80,0, \
            { \
               {"2",0,0},{"3",0,0x80},{"4",0,0x40},{"5",0,0xc0} \
            } \
         } \
      } \
   }, \
   {2,0,0x44,0,0, \
      { \
         {"2 Credits Game",1,0, \
            { \
               {"1 Player",0,0},{"2 Player",0,0x01} \
            } \
         }, \
         {DIP_DIFFICULTY,3,0, \
            { \
               {DIP_EASY,0,3},{DIP_NORMAL,0,0},{DIP_HARD,0,1},{DIP_HARDEST,0,2} \
            } \
         }, \
         {DIP_SOUNDS,8,0, \
            { \
               {DIP_ON,0,0},{DIP_OFF,0,8}\
            } \
         }, \
         {DIP_FREEZE,0x10,0, \
            { \
               {DIP_ON,0,0},{DIP_OFF,0,0x10}\
            } \
         }, \
         {DIP_RACK,0x20,0, \
            { \
               {DIP_ON,0,0},{DIP_OFF,0,0x20}\
            } \
         }, \
         {DIP_CABINET,0x80,0, \
            { \
               {DIP_COCKTAIL,0,0},{DIP_UPRIGHT,0,0x80}\
            } \
         } \
      } \
   } \
   }




INPUTS digduginputs[]=
{
   {K_PL1_UP,0x10000,0x01,0,0},
   {K_PL1_RIGHT,0x10000,0x02,0,0},
   {K_PL1_DOWN,0x10000,0x04,0,0},
   {K_PL1_LEFT,0x10000,0x08,0,0},
   {K_PL1_B1,0x10000,0x10,0,1},
   {K_NO_MATCH,0x10000,0xc0,0,0},

   {K_PL2_UP,0x10001,0x01,0,0},
   {K_PL2_RIGHT,0x10001,0x02,0,0},
   {K_PL2_DOWN,0x10001,0x04,0,0},
   {K_PL2_LEFT,0x10001,0x08,0,0},
   {K_PL2_B1,0x10001,0x10,0,1},
   {K_NO_MATCH,0x10000,0xc0,0,0},

   {K_PL1_B1,0x10002,0x03,0,0},
   {K_PL1_START,0x10002,0x04,0,1},
   {K_PL2_START,0x10002,0x08,0,1},
   {K_COIN1,0x10002,0x10,0,1},
   {K_COIN2,0x10002,0x20,0,1},
   {K_NO_MATCH,0x10002,0x40,0,1},
   {K_NO_MATCH,0x10002,0x80,0,0},
   {-1,-1,0,0,0}
};

#endif
