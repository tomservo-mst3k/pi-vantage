#ifndef _SCRAM_BRD_H_
#define _SCRAM_BRD_H_

ROMSTRUCT scramcode[]=
{
   {"2d.k",0x0000,0x0800,0x0000},
   {"2e.k",0x0800,0x0800,0x0000},
   {"2f.k",0x1000,0x0800,0x0000},
   {"2h.k",0x1800,0x0800,0x0000},
   {"2j.k",0x2000,0x0800,0x0000},
   {"2l.k",0x2800,0x0800,0x0000},
   {"2m.k",0x3000,0x0800,0x0000},
   {"2p.k",0x3800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT scramgfx[]=
{
   {"5f.k",0x0000,0x0800,0x0000},
   {"5h.k",0x0800,0x0800,0x0000},
   {"",0,0,0}
};


ROMSTRUCT scramcol[]=
{
   {"82s123.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT scramsndcode[]=
{
  {"5c",0x0000,0x0800,0x0000},
  {"5d",0x0800,0x0800,0x0000},
  {"5e",0x1000,0x0800,0x0000},
  {"",0,0,0}
};

/* Exile (2026) - original homebrew for Scramble-type hardware, written for the
   Raspberry Pi port. Main CPU 0000-3fff, sound CPU 0000-17ff. */
ROMSTRUCT exilecode[]=
{
   {"ex2d.bin",0x0000,0x0800,0x0000},
   {"ex2e.bin",0x0800,0x0800,0x0000},
   {"ex2f.bin",0x1000,0x0800,0x0000},
   {"ex2h.bin",0x1800,0x0800,0x0000},
   {"ex2j.bin",0x2000,0x0800,0x0000},
   {"ex2l.bin",0x2800,0x0800,0x0000},
   {"ex2m.bin",0x3000,0x0800,0x0000},
   {"ex2p.bin",0x3800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT exilesndcode[]=
{
   {"ex5c.bin",0x0000,0x0800,0x0000},
   {"ex5d.bin",0x0800,0x0800,0x0000},
   {"ex5e.bin",0x1000,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT exilegfx[]=
{
   {"ex5f.bin",0x0000,0x0800,0x0000},
   {"ex5h.bin",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT exilecol[]=
{
   {"exile.clr",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT theendcode[]=
{
   {"ic13_1t.bin",0x0000,0x0800,0x0000},
   {"ic14_2t.bin",0x0800,0x0800,0x0000},
   {"ic15_3t.bin",0x1000,0x0800,0x0000},
   {"ic16_4t.bin",0x1800,0x0800,0x0000},
   {"ic17_5t.bin",0x2000,0x0800,0x0000},
   {"ic18_6t.bin",0x2800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT theendsndcode[]=
{
   {"ic56_1.bin",0x0000,0x0800,0x0000},
   {"ic55_2.bin",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT theendgfx[]=
{
   {"ic30_2c.bin",0x0000,0x0800,0x0000},
   {"ic31_1c.bin",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT theendcol[]=
{
   {"6331-1j.86",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT atlantiscode[]=
{
   {"2c",0x0000,0x0800,0x0000},
   {"2e",0x0800,0x0800,0x0000},
   {"2f",0x1000,0x0800,0x0000},
   {"2h",0x1800,0x0800,0x0000},
   {"2j",0x2000,0x0800,0x0000},
   {"2l",0x2800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT atlantissndcode[]=
{
   {"5c",0x0000,0x0800,0x0000},
   {"5d",0x0800,0x0800,0x0000},
   {"5e",0x1000,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT atlantisgfx[]=
{
   {"5f",0x0000,0x0800,0x0000},
   {"5h",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT atlantiscol[]=
{
   {"82s123.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT triplepcode[]=
{
   {"triplep.2g",0x0000,0x1000,0x0000},
   {"triplep.2h",0x1000,0x1000,0x0000},
   {"triplep.2k",0x2000,0x1000,0x0000},
   {"triplep.2l",0x3000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT triplepgfx[]=
{
   {"triplep.5f",0x0000,0x0800,0x0000},
   {"triplep.5h",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT triplepcol[]=
{
   {"tripprom.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT devilfishcode[]=
{
   {"u26.1",0x0000,0x0800,0x0000},
   {"u56.2",0x0800,0x0800,0x0000},
   {"u69.3",0x1000,0x0800,0x0000},
   {"u98.4",0x1800,0x0800,0x0000},
   {"u114.5",0x2000,0x0800,0x0000},
   {"u133.6",0x2800,0x0800,0x0000},
   {"u143.7",0x3000,0x0800,0x0000},
   {"u163.8",0x3800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT devilfishsndcode[]=
{
   {"u39.9",0x0000,0x0800,0x0000},
   {"u51.10",0x0800,0x0800,0x0000},
   {"u78.11",0x1000,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT devilfishgfx[]=
{
   {"u72.12",0x0000,0x1000,0x0000},
   {"u101.13",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT devilfishcol[]=
{
   {"82s123.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};

ROMSTRUCT marscode[]=
{
   {"u26.3",0x0000,0x0800,0x0000},
   {"u56.4",0x0800,0x0800,0x0000},
   {"u69.5",0x1000,0x0800,0x0000},
   {"u98.6",0x1800,0x0800,0x0000},
   {"u114.7",0x2000,0x0800,0x0000},
   {"u133.8",0x2800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT marssndcode[]=
{
   {"u39.9",0x0000,0x0800,0x0000},
   {"u51.10",0x0800,0x0800,0x0000},
   {"u78.11",0x1000,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT marsgfx[]=
{
   {"u72.1",0x0000,0x0800,0x0000},
   {"u101.2",0x0800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT marscol[]=
{
   {"82s123.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};


ROMSTRUCT hotshockcode[]=
{
   {"hotshock.l10",0x0000,0x1000,0x0000},
   {"hotshock.l9",0x1000,0x1000,0x0000},
   {"hotshock.l8",0x2000,0x1000,0x0000},
   {"hotshock.l7",0x3000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT hotshocksndcode[]=
{
   {"hotshock.b3",0x0000,0x1000,0x0000},
   {"hotshock.b4",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT hotshockgfx[]=
{
   {"hotshock.h4",0x0000,0x1000,0x0000},
   {"hotshock.h5",0x1000,0x1000,0x0000},
   {"",0,0,0}
};

ROMSTRUCT hotshockcol[]=
{
   {"82s123.6e",0x0000,0x0020,0x0000},
   {"",0,0,0}
};


//layout of chars
SPRLAYOUT devilclayout={16,256,2,{2*256*8*8,0},{7,6,5,4,3,2,1,0},{0,1,2,3,4,5,6,7},8};


//layout of sprites
SPRLAYOUT devilslayout={16,64,2,{2*64*16*16,0},
   {7,6,5,4,3,2,1,0,8*8+7,8*8+6,8*8+5,8*8+4,8*8+3,8*8+2,8*8+1,8*8},
   {0,1,2,3,4,5,6,7,16,17,18,19,20,21,22,23},32};




GFXDETAILS devilfishgfxs[]=
{
   {0,0,8,8,&devilclayout,-1,TYPE_CHAR},
   {0x0800,0,16,16,&devilslayout,-1,TYPE_SPR},
   {-1,0,0,0,0,0,0}
};



INPUTS scraminputs[]=
{
   {K_PL2_UP,0x8100,0x01,0,0},
   {K_PL1_B2,0x8100,0x02,0,0},
   {K_COIN3,0x8100,0x04,0,0},
   {K_PL1_B1,0x8100,0x08,0,0},
   {K_PL1_RIGHT,0x8100,0x10,0,0},
   {K_PL1_LEFT,0x8100,0x20,0,0},
   {K_COIN2,0x8100,0x40,0,0},
   {K_COIN1,0x8100,0x80,0,0},

   {K_PL2_B2,0x8101,0x04,0,0},
   {K_PL2_B1,0x8101,0x08,0,0},
   {K_PL2_RIGHT,0x8101,0x10,0,0},
   {K_PL2_LEFT,0x8101,0x20,0,0},
   {K_PL2_START,0x8101,0x40,0,0},
   {K_PL1_START,0x8101,0x80,0,0},

   {K_PL2_DOWN,0x8102,0x01,0,0},
   {K_PL1_UP,0x8102,0x10,0,0},
   {K_PL1_DOWN,0x8102,0x40,0,0},
   {-1,-1,0,0,0}
};



INPUTS atlantisinputs[]=
{
   {K_PL2_UP,0x8100,0x01,0,0},
   {K_PL1_B2,0x8100,0x02,0,0},
   {K_NO_MATCH,0x8100,0x04,0,0},
   {K_PL1_B1,0x8100,0x08,0,0},
   {K_PL1_RIGHT,0x8100,0x10,0,0},
   {K_PL1_LEFT,0x8100,0x20,0,0},
   {K_COIN1,0x8100,0x40,0,0},
   {K_COIN2,0x8100,0x80,0,0},

   {K_PL2_B2,0x8101,0x04,0,0},
   {K_PL2_B1,0x8101,0x08,0,0},
   {K_PL2_RIGHT,0x8101,0x10,0,0},
   {K_PL2_LEFT,0x8101,0x20,0,0},
   {K_PL2_START,0x8101,0x40,0,0},
   {K_PL1_START,0x8101,0x80,0,0},

   {K_PL2_DOWN,0x8102,0x01,0,0},
   {K_PL1_UP,0x8102,0x10,0,0},
   {K_NO_MATCH,0x8102,0x20,0,0},
   {K_PL1_DOWN,0x8102,0x40,0,0},
   {K_NO_MATCH,0x8102,0x80,0,0},

   {-1,-1,0,0,0}
};

INPUTS triplepinputs[]=
{
   {K_PL2_UP,0x8100,0x01,0,0},
   {K_NO_MATCH,0x8100,0x02,0,0},
   {K_COIN3,0x8100,0x04,0,0},
   {K_PL1_B1,0x8100,0x08,0,0},
   {K_PL1_RIGHT,0x8100,0x10,0,0},
   {K_PL1_LEFT,0x8100,0x20,0,0},
   {K_COIN2,0x8100,0x40,0,0},
   {K_COIN1,0x8100,0x80,0,0},

   {K_NO_MATCH,0x8101,0x04,0,0},
   {K_PL2_B1,0x8101,0x08,0,0},
   {K_PL2_RIGHT,0x8101,0x10,0,0},
   {K_PL2_LEFT,0x8101,0x20,0,0},
   {K_PL2_START,0x8101,0x40,0,0},
   {K_PL1_START,0x8101,0x80,0,0},

   {K_PL2_DOWN,0x8102,0x01,0,0},
   {K_PL1_UP,0x8102,0x10,0,0},
   {K_PL1_DOWN,0x8102,0x40,0,0},

   {-1,-1,0,0,0}
};

INPUTS devilfishinputs[]=
{
   {K_PL2_UP,0x8100,0x01,0,0},
   {K_NO_MATCH,0x8100,0x02,0,0},
   {K_NO_MATCH,0x8100,0x04,0,0},
   {K_PL1_B1,0x8100,0x08,0,0},
   {K_PL1_RIGHT,0x8100,0x10,0,0},
   {K_PL1_LEFT,0x8100,0x20,0,0},
   {K_COIN2,0x8100,0x40,0,0},
   {K_COIN1,0x8100,0x80,0,0},

   {K_NO_MATCH,0x8102,0x04,0,0},
   {K_PL2_B1,0x8102,0x08,0,0},
   {K_PL2_RIGHT,0x8102,0x10,0,0},
   {K_PL2_LEFT,0x8102,0x20,0,0},
   {K_PL2_START,0x8102,0x40,0,0},
   {K_PL1_START,0x8102,0x80,0,0},

   {K_PL2_DOWN,0x8108,0x01,0,0},
   {K_PL1_UP,0x8108,0x10,0,0},
   {K_NO_MATCH,0x8108,0x20,0,0},
   {K_PL1_DOWN,0x8108,0x40,0,0},
   {K_NO_MATCH,0x8108,0x80,0,0},

   {-1,-1,0,0,0}
};

INPUTS marsinputs[]=
{
   {K_PL1_UP,0x8100,0x01,0,0},
   {K_COIN3,0x8100,0x02,0,0},
   {K_PL2_RIGHT,0x8100,0x04,0,0},
   {K_PL2_LEFT,0x8100,0x08,0,0},
   {K_PL1_RIGHT,0x8100,0x10,0,0},
   {K_PL1_LEFT,0x8100,0x20,0,0},
   {K_COIN2,0x8100,0x40,0,0},
   {K_COIN1,0x8100,0x40,0,0},

   {K_NO_MATCH,0x8102,0x04,0,0},//these are all 2 joystcik cocktail mode inputs
   {K_NO_MATCH,0x8102,0x08,0,0},
   {K_NO_MATCH,0x8102,0x10,0,0},
   {K_NO_MATCH,0x8102,0x20,0,0},
   {K_PL2_START,0x8102,0x40,0,0},
   {K_PL1_START,0x8102,0x80,0,0},

   {K_PL1_UP,0x8108,0x10,0,0},
   {K_PL2_DOWN,0x8108,0x20,0,0},
   {K_PL1_DOWN,0x8108,0x40,0,0},
   {K_PL2_UP,0x8108,0x80,0,0},

   {-1,-1,0,0,0}
};


INPUTS hotshockinputs[]=
{
   {K_PL1_UP,0x8000,0x01,128,0},
   {K_PL1_DOWN,0x8000,0x04,128,0},
   {K_PL1_B1,0x8000,0x08,128,0},
   {K_PL1_RIGHT,0x8000,0x10,128,0},
   {K_PL1_LEFT,0x8000,0x20,128,0},

   {K_COIN1,0x8001,0x04,128,0},
   {K_COIN2,0x8001,0x08,128,0},
   {K_COIN3,0x8001,0x10,128,0},
   {K_PL2_START,0x8001,0x40,128,0},
   {K_PL1_START,0x8001,0x80,128,0},
   {K_PL1_RIGHT,0x8001,0x10,128,0},
   {K_PL1_LEFT,0x8001,0x20,128,0},

   {-1,-1,0,0,0}
};

#define SCRAMDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1},{"5",0,2},{"255",0,3} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CREDIT,0,0, \
            { \
               {"A 1/1 B 2/1 C 1/1",0,0},{"A 1/2 B 1/1 C 1/2",0,2}, \
               {"A 1/3 B 3/1 C 1/3",0,4},{"A 1/4 B 4/1 C 1/4",0,6} \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,8} \
            } \
         } \
      } \
   } \
   }

#define ATLANTISDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,1} \
            } \
         }, \
         {DIP_LIVES,2,0, \
            { \
               {"3",0,2},{"5",0,0} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CREDIT,0,0, \
            { \
               {"A 1/3 B 2/1",0,2},{"A 1/6 B 1/1",0,0}, \
               {"A 1/99 B 1/99",0,4} \
            } \
         }, \
      } \
   } \
   }

#define TRIPLEPDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1},{"5",0,2},{"255",0,3} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CREDIT,0,0, \
            { \
               {"A 1/1 B 2/1 C 1/1",0,0},{"A 1/2 B 1/1 C 1/2",0,2}, \
               {"A 1/3 B 3/1 C 1/3",0,4},{"A 1/4 B 4/1 C 1/4",0,6} \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,8} \
            } \
         }, \
         {"Service",0,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x20} \
            } \
         }, \
         {"Rack Test",0,0, \
            { \
               {DIP_ON,0,0x80},{DIP_OFF,0,0} \
            } \
         } \
      } \
   } \
   }


#define DEVLIFISHDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_BONUS,0,0, \
            { \
               {"10000",0,0},{"15000",0,1} \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,2} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"4",0,0},{"5",0,2} \
            } \
         }, \
         {DIP_COINA,4,0, \
            { \
               {DIP_2C_1C,0,0},{DIP_1C_1C,0,4} \
            } \
         }, \
         {DIP_COINB,8,0, \
            { \
               {DIP_1C_3C,0,8},{DIP_1C_5C,0,0} \
            } \
         } \
      } \
   } \
   }

#define HOTSHOCKDIPS \
   { \
   {1,0,0,0,0, \
      { \
         {DIP_COINB,0,0, \
            { \
               {DIP_2C_1C,0,0x08},{DIP_2C_2C,0,0x09},{DIP_1C_1C,0,0x00}, \
               {DIP_2C_3C,0,0x0a},{DIP_2C_4C,0,0x0b},{DIP_1C_2C,0,0x01}, \
               {DIP_2C_5C,0,0x0c},{DIP_2C_6C,0,0x0d},{DIP_1C_3C,0,0x02}, \
               {DIP_2C_7C,0,0x0e},{DIP_2C_8C,0,0x0f},{DIP_1C_4C,0,0x03}, \
               {DIP_1C_5C,0,0x04},{DIP_1C_6C,0,0x05},{DIP_1C_7C,0,0x06}, \
               {DIP_1C_8C,0,0x07} \
            } \
         }, \
         {DIP_COINA,0,0, \
            { \
               {DIP_2C_1C,0,0x80},{DIP_2C_2C,0,0x90},{DIP_1C_1C,0,0x00}, \
               {DIP_2C_3C,0,0xa0},{DIP_2C_4C,0,0xb0},{DIP_1C_2C,0,0x10}, \
               {DIP_2C_5C,0,0xc0},{DIP_2C_6C,0,0xd0},{DIP_1C_3C,0,0x20}, \
               {DIP_2C_7C,0,0xe0},{DIP_2C_8C,0,0xf0},{DIP_1C_4C,0,0x30}, \
               {DIP_1C_5C,0,0x40},{DIP_1C_6C,0,0x50},{DIP_1C_7C,0,0x60}, \
               {DIP_1C_8C,0,0x70} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_LIVES,1,0, \
            { \
               {"2",0,0},{"3",0,1},{"4",0,2},{"5",0,3} \
            } \
         }, \
         {"Language",4,0, \
            { \
               {"English",0,4},{"Italian",0,0} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"75000",0,0},{"150000",0,0x08},{"200000",0,0x10},{"None",0,0x18} \
            } \
         }, \
         {DIP_CABINET,0,0, \
            { \
               {DIP_UPRIGHT,0,0},{DIP_COCKTAIL,0,0x80} \
            } \
         } \
      } \
   } \
   }

/*
*/

#endif
