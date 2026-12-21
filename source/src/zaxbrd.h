#ifndef _ZAX_BRD_H_
#define _ZAX_BRD_H_

ROMSTRUCT zaxcode[]=
{
   {"zaxxon.3",0x0000,0x2000,0x0000},
   {"zaxxon.2",0x2000,0x2000,0x0000},
   {"zaxxon.1",0x4000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT zaxgfx[]=
{
   {"zaxxon.14",0x0000,0x0800,0x0000},
   {"zaxxon.15",0x0800,0x0800,0x0000},

   {"zaxxon.6",0x1000,0x2000,0x0000},
   {"zaxxon.5",0x3000,0x2000,0x0000},
   {"zaxxon.4",0x5000,0x2000,0x0000},

   {"zaxxon.11",0x7000,0x2000,0x0000},
   {"zaxxon.12",0x9000,0x2000,0x0000},
   {"zaxxon.13",0xb000,0x2000,0x0000},

   {"zaxxon.8",0xd000,0x2000,0x0000},
   {"zaxxon.7",0xf000,0x2000,0x0000},
   {"zaxxon.10",0x11000,0x2000,0x0000},
   {"zaxxon.9",0x13000,0x2000,0x0000},

   {"",0,0,0}
};
ROMSTRUCT zaxcol[]=
{
   {"zaxxon.u98",0x0000,0x0100,0x0000},
   {"zaxxon.u72",0x0100,0x0100,0x0000},
   {"",0,0,0}
};

INPUTS zaxinputs[]=
{
   {K_PL1_RIGHT,0xc000,0x01,128,0},
   {K_PL1_LEFT,0xc000,0x02,128,0},
   {K_PL1_DOWN,0xc000,0x04,128,0},
   {K_PL1_UP,0xc000,0x08,128,0},
   {K_PL1_B1,0xc000,0x10,128,0},
   {K_PL2_RIGHT,0xc001,0x01,128,0},
   {K_PL2_LEFT,0xc001,0x02,128,0},
   {K_PL2_DOWN,0xc001,0x04,128,0},
   {K_PL2_UP,0xc001,0x08,128,0},
   {K_PL2_B1,0xc001,0x10,128,0},
   {K_PL1_START,0xc100,0x04,128,0},
   {K_PL2_START,0xc100,0x08,128,0},
   {K_COIN1,0xc100,0x20,128,1},
   {K_COIN2,0xc100,0x40,128,1},
   {K_COIN3,0xc100,0x80,128,1},

   {-1,-1,0,0,0}
};

//layout of chars
SPRLAYOUT zaxclayout={32,256,3,{0,256*8*8,-1},{7,6,5,4,3,2,1,0},{0,1,2,3,4,5,6,7,8},8};
//layout of tiles
SPRLAYOUT zaxtlayout={1,1024,3,{0,1024*8*8,2*1024*8*8},{7,6,5,4,3,2,1,0},{0,1,2,3,4,5,6,7,8},8};
//layout of big sprites
SPRLAYOUT zaxbslayout={32,64,3,{0,64*128*8,2*64*128*8},
               {7,6, 5, 4, 3, 2, 1, 0,8*8+7, 8*8+6, 8*8+5, 8*8+4, 8*8+3, 8*8+2, 8*8+1, 8*8+0,
               16*8+7, 16*8+6, 16*8+5, 16*8+4, 16*8+3, 16*8+2, 16*8+1, 16*8+0,
               24*8+7, 24*8+6, 24*8+5, 24*8+4, 24*8+3, 24*8+2, 24*8+1, 24*8+0 },
               {0,1,2,3,4,5,6,7,32,33,34,35,36,37,38,39,64,65,66,67,68,69,70,71,96,97,98,99,100,101,102,103},128};

GFXDETAILS zaxgfxs[]=
{
   {0,0,8,8,&zaxclayout,-1,TYPE_CHAR},
   {0x1000,0,8,8,&zaxtlayout,-1,TYPE_TILE},
   {0x7000,0,32,32,&zaxbslayout,-1,TYPE_BIG},
   {-1,0,0,0,0,0,0}
};

ROMSTRUCT szaxcode[]=
{
   {"suzaxxon.3",0x0000,0x2000,0x0000},
   {"suzaxxon.2",0x2000,0x2000,0x0000},
   {"suzaxxon.1",0x4000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT szaxgfx[]=
{
   {"suzaxxon.14",0x0000,0x0800,0x0000},
   {"suzaxxon.15",0x0800,0x0800,0x0000},

   {"suzaxxon.6",0x1000,0x2000,0x0000},
   {"suzaxxon.5",0x3000,0x2000,0x0000},
   {"suzaxxon.4",0x5000,0x2000,0x0000},

   {"suzaxxon.11",0x7000,0x2000,0x0000},
   {"suzaxxon.12",0x9000,0x2000,0x0000},
   {"suzaxxon.13",0xb000,0x2000,0x0000},

   {"suzaxxon.8",0xd000,0x2000,0x0000},
   {"suzaxxon.7",0xf000,0x2000,0x0000},
   {"suzaxxon.10",0x11000,0x2000,0x0000},
   {"suzaxxon.9",0x13000,0x2000,0x0000},

   {"",0,0,0}
};

ROMSTRUCT szaxcol[]=
{
   {"suzaxxon.u98",0x0000,0x0100,0x0000},
   {"suzaxxon.u72",0x0100,0x0100,0x0000},
   {"",0,0,0}
};



ROMSTRUCT futspycode[]=
{
   {"fs_snd.u27",0x0000,0x2000,0x0000},
   {"fs_snd.u28",0x2000,0x2000,0x0000},
   {"fs_snd.u29",0x4000,0x2000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT futspygfx[]=
{
   {"fs_snd.u68",0x0000,0x0800,0x0000},
   {"fs_snd.u69",0x0800,0x0800,0x0000},

   {"fs_vid.113",0x1000,0x2000,0x0000},
   {"fs_vid.112",0x3000,0x2000,0x0000},
   {"fs_vid.111",0x5000,0x2000,0x0000},

   {"fs_vid.u77",0x7000,0x2000,0x0000},
   {"fs_vid.u78",0x9000,0x2000,0x0000},
   {"fs_vid.u79",0xb000,0x2000,0x0000},

   {"fs_vid.u91",0xd000,0x2000,0x0000},
   {"fs_vid.u90",0xf000,0x2000,0x0000},
   {"fs_vid.u93",0x11000,0x2000,0x0000},
   {"fs_vid.u92",0x13000,0x2000,0x0000},

   {"",0,0,0}
};

ROMSTRUCT futspycol[]=
{
   {"futrprom.u98",0x0000,0x0100,0x0000},
   {"futrprom.u72",0x0100,0x0100,0x0000},
   {"",0,0,0}
};



#define ZAXDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,3,0, \
            { \
               {"10000",0,3},{"20000",0,1},{"30000",0,2},{"40000",0,0} \
            } \
         }, \
         {DIP_DIFFICULTY,0x0c,0, \
            { \
               {DIP_EASY,0,0x0c},{DIP_NORMAL,0,4},{DIP_HARD,0,8},{DIP_HARDEST,0,0} \
            } \
         }, \
         {DIP_LIVES,0x30,0, \
            { \
               {"3",0,0x30},{"4",0,0x10},{"5",0,0x20},{"Infinite",0,0} \
            } \
         }, \
         {DIP_SOUNDS,0x40,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x40} \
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
         {DIP_COINB,3,0, \
            { \
               {DIP_1C_1C,0,0x03},{DIP_1C_2C,0,0x0d},{DIP_1C_3C,0,0x05}, \
               {DIP_1C_4C,0,0x09},{DIP_1C_5C,0,0x01},{DIP_1C_6C,0,0x0e}, \
               {DIP_2C_1C,0,0x0b},{DIP_3C_1C,0,0x07},{DIP_4C_1C,0,0x0f}, \
               {"2Coins/1Credit 5/3 6/4",0,0x06},{"2Coins/1Credit 3/2 4/3",0,0x0a}, \
               {"1Coins/1Credit 5/6",0,0x02},{"1Coins/1Credit 4/5",0,0x0c}, \
               {"1Coins/1Credit 2/3",0,0x04},{"1Coins/2Credits 5/11",0,0x08}, \
               {"1Coins/2Credits 4/9",0,0x00} \
            } \
         }, \
         {DIP_COINA,0x30,0, \
            { \
               {DIP_1C_1C,0,0x30},{DIP_1C_2C,0,0xd0},{DIP_1C_3C,0,0x50}, \
               {DIP_1C_4C,0,0x90},{DIP_1C_5C,0,0x10},{DIP_1C_6C,0,0xe0}, \
               {DIP_2C_1C,0,0xb0},{DIP_3C_1C,0,0x70},{DIP_4C_1C,0,0xf0}, \
               {"2Coins/1Credit 5/3 6/4",0,0x60},{"2Coins/1Credit 3/2 4/3",0,0xa0}, \
               {"1Coins/1Credit 5/6",0,0x20},{"1Coins/1Credit 4/5",0,0xc0}, \
               {"1Coins/1Credit 2/3",0,0x40},{"1Coins/2Credits 5/11",0,0x80}, \
               {"1Coins/2Credits 4/9",0,0x00} \
            } \
         } \
      } \
   } \
   }

#define SZAXDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,0x03,0, \
            { \
               {"10000",0,3},{"20000",0,1},{"30000",0,2},{"40000",0,0} \
            } \
         }, \
         {DIP_DIFFICULTY,0x04,0, \
            { \
               {DIP_NORMAL,0,4},{DIP_HARD,0,8} \
            } \
         }, \
         {DIP_LIVES,0x30,0, \
            { \
               {"3",0,0x30},{"4",0,0x10},{"5",0,0x20}, {"Infinite",0,0} \\
            } \
         }, \
         {DIP_SOUNDS,0x40,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x40} \
            } \
         }, \
         {DIP_CABINET,0x80,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,0x80} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_COINB,3,0, \
            { \
               {DIP_1C_1C,0,0x03},{DIP_1C_2C,0,0x0d},{DIP_1C_3C,0,0x05}, \
               {DIP_1C_4C,0,0x09},{DIP_1C_5C,0,0x01},{DIP_1C_6C,0,0x0e}, \
               {DIP_2C_1C,0,0x0b},{DIP_3C_1C,0,0x07},{DIP_4C_1C,0,0x0f}, \
               {"2Coins/1Credit 5/3 6/4",0,0x06},{"2Coins/1Credit 3/2 4/3",0,0x0a}, \
               {"1Coins/1Credit 5/6",0,0x02},{"1Coins/1Credit 4/5",0,0x0c}, \
               {"1Coins/1Credit 2/3",0,0x04},{"1Coins/2Credits 5/11",0,0x08}, \
               {"1Coins/2Credits 4/9",0,0x00} \
            } \
         }, \
         {DIP_COINA,0x30,0, \
            { \
               {DIP_1C_1C,0,0x30},{DIP_1C_2C,0,0xd0},{DIP_1C_3C,0,0x50}, \
               {DIP_1C_4C,0,0x90},{DIP_1C_5C,0,0x10},{DIP_1C_6C,0,0xe0}, \
               {DIP_2C_1C,0,0xb0},{DIP_3C_1C,0,0x70},{DIP_4C_1C,0,0xf0}, \
               {"2Coins/1Credit 5/3 6/4",0,0x60},{"2Coins/1Credit 3/2 4/3",0,0xa0}, \
               {"1Coins/1Credit 5/6",0,0x20},{"1Coins/1Credit 4/5",0,0xc0}, \
               {"1Coins/1Credit 2/3",0,0x40},{"1Coins/2Credits 5/11",0,0x80}, \
               {"1Coins/2Credits 4/9",0,0x00} \
            } \
         } \
      } \
   } \
   }




#endif


