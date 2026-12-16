#ifndef _AMDBRD
#define _AMDBRD

ROMSTRUCT amidarcode[]=
{
   {"amidar.2c",0x0000,0x1000,0x0000},
   {"amidar.2e",0x1000,0x1000,0x0000},
   {"amidar.2f",0x2000,0x1000,0x0000},
   {"amidar.2h",0x3000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT amidargfx[]=
{
   {"amidar.5f",0x0000,0x0800,0x0000},
   {"amidar.5h",0x0800,0x0800,0x0000},
   {"",0,0,0}
};


ROMSTRUCT amidarcol[]=
{
   {"amidar.clr",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT amidarsndcode[]=
{
   {"amidar.5c",0x0000,0x1000,0x0000},
   {"amidar.5d",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT amidarcodeu[]=
{
   {"amidarus.2c",0x0000,0x1000,0x0000},
   {"amidarus.2e",0x1000,0x1000,0x0000},
   {"amidarus.2f",0x2000,0x1000,0x0000},
   {"amidarus.2h",0x3000,0x1000,0x0000},
   {"amidarus.2j",0x4000,0x1000,0x0000},
   {"",0,0,0}
};


ROMSTRUCT amidargfxu[]=
{
   {"amidarus.5f",0x0000,0x0800,0x0000},
   {"amidarus.5h",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT turtlescode[]=
{
   {"turt_vid.2c",0x0000,0x1000,0x0000},
   {"turt_vid.2e",0x1000,0x1000,0x0000},
   {"turt_vid.2f",0x2000,0x1000,0x0000},
   {"turt_vid.2h",0x3000,0x1000,0x0000},
   {"turt_vid.2j",0x4000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT turtlesgfx[]=
{
   {"turt_vid.5h",0x0000,0x0800,0x0000},
   {"turt_vid.5f",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT turtlescol[]=
{
   {"turtles.clr",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT turtlessndcode[]=
{
   {"turt_snd.5c",0x0000,0x1000,0x0000},
   {"turt_snd.5d",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT _600code[]=
{
   {"600_vid.2c",0x0000,0x1000,0x0000},
   {"600_vid.2e",0x1000,0x1000,0x0000},
   {"600_vid.2f",0x2000,0x1000,0x0000},
   {"600_vid.2h",0x3000,0x1000,0x0000},
   {"600_vid.2j",0x4000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT _600sndcode[]=
{
   {"600_snd.5c",0x0000,0x1000,0x0000},
   {"600_snd.5d",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT _600gfx[]=
{
   {"600_vid.5h",0x0000,0x0800,0x0000},
   {"600_vid.5f",0x0800,0x0800,0x0000},
   {"",0,0,0}
};




INPUTS amidarinputs[]=
{
   {K_PL2_UP,0xb000,0x01,0,0},
   {K_NO_MATCH,0xb000,0x02,0,0},
   {K_COIN3,0xb000,0x04,0,0},
   {K_PL1_B1,0xb000,0x08,0,0},
   {K_PL1_RIGHT,0xb000,0x10,0,0},
   {K_PL1_LEFT,0xb000,0x20,0,0},
   {K_COIN2,0xb000,0x40,0,0},
   {K_COIN1,0xb000,0x80,0,0},

   {K_NO_MATCH,0xb010,0x04,0,0},
   {K_PL2_B1,0xb010,0x08,0,0},
   {K_PL2_RIGHT,0xb010,0x10,0,0},
   {K_PL2_LEFT,0xb010,0x20,0,0},
   {K_PL2_START,0xb010,0x40,0,0},
   {K_PL1_START,0xb010,0x80,0,0},

   {K_PL2_DOWN,0xb020,0x01,0,0},
   {K_PL1_UP,0xb020,0x10,0,0},
   {K_NO_MATCH,0xb020,0x20,0,0},
   {K_PL1_DOWN,0xb020,0x40,0,0},
   {-1,-1,0,0,0}
};

//layout of chars
SPRLAYOUT amdclayout={16,256,2,{256*8*8,0},{7,6,5,4,3,2,1,0},{0,1,2,3,4,5,6,7},8};

//layout of sprites
SPRLAYOUT amdslayout={16,64,2,{256*8*8,0},
   {7,6,5,4,3,2,1,0,8*8+7,8*8+6,8*8+5,8*8+4,8*8+3,8*8+2,8*8+1,8*8},
   {0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23},32};

GFXDETAILS amdgfxs[]=
{
   {0,0,8,8,&amdclayout,-1,TYPE_CHAR},
   {0,0,16,16,&amdslayout,-1,TYPE_SPR},
   {-1,0,0,0,0,0,0}
};



#define AMIDARDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_LIVES,3,0, \
            { \
               {"3",0,3},{"4",0,4},{"5",0,1},{"255",0,0} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_SOUNDS,0,0, \
            { \
               {DIP_OFF,0,2},{DIP_ON,0,0} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"30000 70000",0,0},{"50000 80000",0,4} \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,8} \
            } \
         } \
      } \
   }, \
   {3,0,0,0,0, \
      { \
         {DIP_COINA,0x0f,0, \
            { \
               {DIP_4C_1C,0,0x04},{DIP_3C_1C,0,0x0a},{DIP_2C_1C,0,0x01}, \
               {DIP_3C_2C,0,0x02},{DIP_4C_3C,0,0x08},{DIP_1C_1C,0,0x0f}, \
               {DIP_3C_4C,0,0x0c},{DIP_2C_3C,0,0x0e},{DIP_1C_2C,0,0x07}, \
               {DIP_2C_5C,0,0x06},{DIP_1C_3C,0,0x0b},{DIP_1C_4C,0,0x03}, \
               {DIP_1C_5C,0,0x0d},{DIP_1C_6C,0,0x05},{DIP_1C_7C,0,0x09}, \
               {DIP_FREE,0,0x00} \
            } \
         }, \
         {DIP_COINB,0xf0,0, \
            { \
               {DIP_4C_1C,0,0x40},{DIP_3C_1C,0,0xa0},{DIP_2C_1C,0,0x10}, \
               {DIP_3C_2C,0,0x20},{DIP_4C_3C,0,0x80},{DIP_1C_1C,0,0xf0}, \
               {DIP_3C_4C,0,0xc0},{DIP_2C_3C,0,0xe0},{DIP_1C_2C,0,0x70}, \
               {DIP_2C_5C,0,0x60},{DIP_1C_3C,0,0xb0},{DIP_1C_4C,0,0x30}, \
               {DIP_1C_5C,0,0xd0},{DIP_1C_6C,0,0x50},{DIP_1C_7C,0,0x90}, \
               {"Disable",0,0x00} \
            } \
         } \
      } \
   } \
   }

#define TURTLESDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_LIVES,1,0, \
            { \
               {"2",0,0},{"3",0,1},{"4",0,2},{"126",0,3} \
            } \
         } \
      } \
   }, \
   {2,0,0xa0,0,0, \
      { \
         {DIP_COINA,0x00,0, \
            { \
               {"A 1/1 B 2/1 C 1/1",0,0x00},{"A 1/2 B 1/1 C 1/2",0,0x02}, \
               {"A 1/3 B 3/1 C 1/3",0,0x04},{"A 1/4 B 4/1 C 1/4",0,0x06} \
            } \
         }, \
         {DIP_CABINET,0x00,0, \
            { \
               {DIP_UPRIGHT,0,0x00},{DIP_COCKTAIL,0,0x08} \
            } \
         }, \
      } \
   } \
   }



#endif
