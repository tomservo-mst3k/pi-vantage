#ifndef _GUNSMOKE_BRD_H_
#define _GUNSMOKE_BRD_H_


ROMSTRUCT GSmokecode[]=
{
   {"09n_gs03.bin",0x00000,0x8000,0x0000},
   {"10n_gs04.bin",0x10000,0x8000,0x0000},
   {"12n_gs05.bin",0x18000,0x8000,0x0000},
   {"",0,0,0}
};



ROMSTRUCT GSmokegfx[]=
{
   {"11f_gs01.bin",0x00000,0x4000,0x0000}, //chars


   {"06c_gs13.bin",0x04000,0x8000,0x0000}, //tiles
   {"05c_gs12.bin",0x0c000,0x8000,0x0000},
   {"04c_gs11.bin",0x14000,0x8000,0x0000},
   {"02c_gs10.bin",0x1c000,0x8000,0x0000},
   {"06a_gs09.bin",0x24000,0x8000,0x0000},
   {"05a_gs08.bin",0x2c000,0x8000,0x0000},
   {"04a_gs07.bin",0x34000,0x8000,0x0000},
   {"02a_gs06.bin",0x3c000,0x8000,0x0000},

   {"06n_gs22.bin",0x44000,0x8000,0x0000}, //sprites
   {"04n_gs21.bin",0x4c000,0x8000,0x0000},
   {"03n_gs20.bin",0x54000,0x8000,0x0000},
   {"01n_gs19.bin",0x5c000,0x8000,0x0000},
   {"06l_gs18.bin",0x64000,0x8000,0x0000},
   {"04l_gs17.bin",0x6c000,0x8000,0x0000},
   {"03l_gs16.bin",0x74000,0x8000,0x0000},
   {"01l_gs15.bin",0x7c000,0x8000,0x0000},

   {"11c_gs14.bin",0x84000,0x8000,0x0000}, //background

   {"",0,0,0}
};


ROMSTRUCT GSmokecol[]=
{
   {"03b_g-01.bin",0x0000,0x0100,0x0000},
   {"04b_g-02.bin",0x0100,0x0100,0x0000},
   {"05b_g-03.bin",0x0200,0x0100,0x0000},
   {"09d_g-04.bin",0x0300,0x0100,0x0000},
   {"14a_g-06.bin",0x0400,0x0100,0x0000},
   {"15a_g-07.bin",0x0500,0x0100,0x0000},
   {"09f_g-09.bin",0x0600,0x0100,0x0000},
   {"08f_g-08.bin",0x0700,0x0100,0x0000},
   {"",0,0,0}
};


ROMSTRUCT GSmokesnd[]=
{
   {"14h_gs02.bin",0x00000,0x8000,0x0000},
   {"",0,0,0}
};





INPUTS GSmokeinputs[]=
{
   {K_PL1_START,0xc000,0x01,0,0},
   {K_PL2_START,0xc000,0x02,0,0},
   {K_NO_MATCH,0xc000,0x04,0,0},
   {K_NO_MATCH,0xc000,0x08,0,0},
   {K_COIN3,0xc000,0x10,0,0},
   {K_NO_MATCH,0xc000,0x20,0,0},
   {K_COIN2,0xc000,0x40,0,0},
   {K_COIN1,0xc000,0x80,0,0},


   {K_PL1_RIGHT,0xc001,0x01,0,0},
   {K_PL1_LEFT,0xc001,0x02,0,0},
   {K_PL1_DOWN,0xc001,0x04,0,0},
   {K_PL1_UP,0xc001,0x08,0,0},
   {K_PL1_B1,0xc001,0x10,0,0},
   {K_PL1_B2,0xc001,0x20,0,0},
   {K_PL1_B3,0xc001,0x40,0,0},
   {K_NO_MATCH,0xc001,0x80,0,0},

   {K_PL2_RIGHT,0xc002,0x01,0,0},
   {K_PL2_LEFT,0xc002,0x02,0,0},
   {K_PL2_DOWN,0xc002,0x04,0,0},
   {K_PL2_UP,0xc002,0x08,0,0},
   {K_PL2_B1,0xc002,0x10,0,0},
   {K_PL2_B2,0xc002,0x20,0,0},
   {K_PL2_B3,0xc002,0x40,0,0},
   {K_NO_MATCH,0xc002,0x80,0,0},

   {-1,-1,0,0,0}
};


//layout of chars
//SPRLAYOUT GunSmokeclayout={1,1024,2,{4,0},{8,9,10,11,0,1,2,3},{14,12,10,8,6,4,2,0},16};
SPRLAYOUT GunSmokeclayout={1,1024,2,{4,0},{3,2,1,0,11,10,9,8},{0,2,4,6,8,10,12,14},16};


//layout of sprites
SPRLAYOUT GunSmokeslayout={1,2048,4,
   {4,0,2048*64*8+4,2048*64*8},
   { 33*8+0, 33*8+1, 33*8+2, 33*8+3 ,32*8+0, 32*8+1, 32*8+2, 32*8+3,
   8,9,10,11,0,1,2,3},
   { 15*2, 14*2, 13*2, 12*2, 11*2, 10*2, 9*2, 8*2,
         7*2, 6*2, 5*2, 4*2, 3*2, 2*2, 1*2, 0*2 },64};

//layout of tiles
SPRLAYOUT GunSmoketlayout={
   1,512,4,
   { 4,0,512*256*8+4, 512*256*8 },
      {193*8+0, 193*8+1, 193*8+2, 193*8+3,
         192*8+0, 192*8+1, 192*8+2, 192*8+3,
         129*8+0, 129*8+1, 129*8+2, 129*8+3,
         128*8+0, 128*8+1, 128*8+2, 128*8+3,
         65*8+0, 65*8+1, 65*8+2, 65*8+3,
         64*8+0,64*8+1, 64*8+2, 64*8+3,
         8+0, 8+1, 8+2, 8+3,
         0, 1, 2, 3},
   { 0*2, 1*2, 2*2, 3*2, 4*2, 5*2, 6*2, 7*2,
         8*2, 9*2, 10*2, 11*2, 12*2, 13*2, 14*2, 15*2,
         16*2, 17*2, 18*2, 19*2, 20*2, 21*2, 22*2, 23*2,
         24*2, 25*2, 26*2, 27*2, 28*2, 29*2, 30*2, 31*2 },
   256};

GFXDETAILS gsmokegfxs[]=
{
   {0,0,8,8,&GunSmokeclayout,-1,TYPE_CHAR},
   {0x04000,0,32,32,&GunSmoketlayout,-1,TYPE_BIG},
   {0x44000,0,16,16,&GunSmokeslayout,-1,TYPE_SPR},
   {-1,0,0,0,0,0,0}
};

//   { REGION_GFX1, 0, &charlayout,            0, 32 },
//   { REGION_GFX2, 0, &tilelayout,         32*4, 16 }, /* Tiles */
//   { REGION_GFX3, 0, &spritelayout, 32*4+16*16, 16 }, /* Sprites */



#define GSMOKEDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,0x03,0, \
            { \
               {"30K 100K+",0,0x03},{"30K 80K+",0,0x02},{"30K 100K",0,0x01}, \
               {"30K 100K",0,0x00} \
            } \
         }, \
         {"Demo",0x04,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x04} \
            } \
         }, \
         {DIP_CABINET,0x00,0, \
            { \
               {DIP_UPRIGHT,0,0x00},{DIP_COCKTAIL,0,0x08} \
            } \
         }, \
         {DIP_DIFFICULTY,0x30,0, \
            { \
               {DIP_EASY,0,0x20},{DIP_NORMAL,0,0x30},{DIP_HARD,0,0x10},{DIP_HARDEST,0,0x40} \
            } \
         }, \
         {DIP_FREEZE,0x40,0, \
            { \
               {DIP_OFF,0,0x40},{DIP_ON,0,0} \
            } \
         }, \
         {DIP_SERVICE,0x80,0, \
            { \
               {DIP_OFF,0,0x80},{DIP_ON,0,0} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_COINB,7,0, \
            { \
               {DIP_4C_1C,0,0x00},{DIP_3C_1C,0,0x01},{DIP_2C_1C,0,0x02}, \
               {DIP_1C_1C,0,0x07},{DIP_1C_2C,0,0x06},{DIP_1C_3C,0,0x05}, \
               {DIP_1C_4C,0,0x04},{DIP_1C_5C,0,0x03} \
            } \
         }, \
         {DIP_COINA,0x38,0, \
            { \
               {DIP_4C_1C,0,0x00},{DIP_3C_1C,0,0x08},{DIP_2C_1C,0,0x10}, \
               {DIP_1C_1C,0,0x38},{DIP_1C_2C,0,0x30},{DIP_1C_3C,0,0x28}, \
               {DIP_1C_4C,0,0x20},{DIP_1C_5C,0,0x18} \
            } \
         }, \
         {"Continue",0x40,0, \
            { \
               {DIP_OFF,0,0x00},{DIP_ON,0,0x40} \
            } \
         }, \
         {DIP_SOUNDS,0x80,0, \
            { \
               {DIP_OFF,0,0x00},{DIP_ON,0,0x80} \
            } \
         } \
      } \
   } \
   }


#endif

