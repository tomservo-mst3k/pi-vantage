#ifndef _INV_BRD_H_
#define _INV_BRD_H_

ROMSTRUCT invcode[]=
{
   {"invaders.h",0x0000,0x0800,0x0000},
   {"invaders.g",0x0800,0x0800,0x0000},
   {"invaders.f",0x1000,0x0800,0x0000},
   {"invaders.e",0x1800,0x0800,0x0000},
   {"",0,0,0}
};



ROMSTRUCT lrescuecode[]=
{
   {"lrescue.1",0x0000,0x0800,0x0000},
   {"lrescue.2",0x0800,0x0800,0x0000},
   {"lrescue.3",0x1000,0x0800,0x0000},
   {"lrescue.4",0x1800,0x0800,0x0000},
   {"lrescue.5",0x4000,0x0800,0x0000},
   {"lrescue.6",0x4800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT galwarcode[]=
{
   {"galxwars.0",0x0000,0x0400,0x0000},
   {"galxwars.1",0x0400,0x0400,0x0000},
   {"galxwars.2",0x0800,0x0400,0x0000},
   {"galxwars.3",0x0c00,0x0400,0x0000},
   {"galxwars.4",0x4000,0x0400,0x0000},
   {"galxwars.5",0x4400,0x0400,0x0000},
   {"",0,0,0}
};

ROMSTRUCT invpt2code[]=
{
   {"pv.01",0x0000,0x0800,0x0000},
   {"pv.02",0x0800,0x0800,0x0000},
   {"pv.03",0x1000,0x0800,0x0000},
   {"pv.04",0x1800,0x0800,0x0000},
   {"pv.05",0x4000,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT ballbombcode[]=
{
   {"tn01",0x0000,0x0800,0x0000},
   {"tn02",0x0800,0x0800,0x0000},
   {"tn03",0x1000,0x0800,0x0000},
   {"tn04",0x1800,0x0800,0x0000},
   {"tn05-1",0x4000,0x0800,0x0000},
   {"",0,0,0}
};



ROMSTRUCT invrvngecode[]=
{
   {"invrvnge.h",0x0000,0x0800,0x0000},
   {"invrvnge.g",0x0800,0x0800,0x0000},
   {"invrvnge.f",0x1000,0x0800,0x0000},
   {"invrvnge.e",0x1800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT earthinvcode[]=
{
   {"earthinv.h",0x0000,0x0800,0x0000},
   {"earthinv.g",0x0800,0x0800,0x0000},
   {"earthinv.f",0x1000,0x0800,0x0000},
   {"earthinv.e",0x1800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT spacephcode[]=
{
   {"sv01.bin",0x0000,0x0400,0x0000},
   {"sv02.bin",0x0400,0x0400,0x0000},
   {"sv03.bin",0x0800,0x0400,0x0000},
   {"sv04.bin",0x0c00,0x0400,0x0000},
   {"sv05.bin",0x1000,0x0400,0x0000},
   {"sv06.bin",0x1400,0x0400,0x0000},
   {"sv07.bin",0x1800,0x0400,0x0000},
   {"sv08.bin",0x1c00,0x0400,0x0000},
   {"sv09.bin",0x4000,0x0400,0x0000},
   {"sv10.bin",0x4400,0x0400,0x0000},
   {"sv11.bin",0x4800,0x0400,0x0000},
   {"sv12.bin",0x4c00,0x0400,0x0000},
   {"",0,0,0}
};


// Space Laser Added by Carlos Santillan 1.12
ROMSTRUCT spclasercode[]=
{
   {"la01",0x0000,0x0800,0x0000},
   {"spcewarl.2",0x0800,0x0800,0x0000},
   {"la03",0x1000,0x0800,0x0000},
   {"la04",0x1800,0x0800,0x0000},
   {"",0,0,0}
};

ROMSTRUCT lasercode[]=
{
   {"1.u36",0x0000,0x0800,0x0000},
   {"2.u35",0x0800,0x0800,0x0000},
   {"3.u34",0x1000,0x0800,0x0000},
   {"4.u33",0x1800,0x0800,0x0000},
   {"",0,0,0}
};


// Cosmo Added by Carlos Santillan 1.12

ROMSTRUCT cosmocode[]=
{
   {"1.36",0x0000,0x0800,0x0000},
   {"2.35",0x0800,0x0800,0x0000},
   {"3.34",0x1000,0x0800,0x0000},
   {"4.33",0x1800,0x0800,0x0000},
   {"5.32",0x4000,0x0800,0x0000},
   {"6.31",0x4800,0x0800,0x0000},
   {"7.42",0x5000,0x0800,0x0000},

   {"",0,0,0}
};

// Space Chaser Added by Carlos Santillan 1.12
ROMSTRUCT schasrcvcode[]=
{
	{"1",0x0000, 0x0400,0x0000},
	{"2",0x0400, 0x0400,0x0000},
	{"3",0x0800, 0x0400,0x0000},
	{"4",0x0c00, 0x0400,0x0000},
	{"5",0x1000, 0x0400,0x0000},
	{"6",0x1400, 0x0400,0x0000},
	{"7",0x1800, 0x0400,0x0000},
	{"8",0x1c00, 0x0400,0x0000},
	{"9",0x4000, 0x0400,0x0000},
	{"10",0x4400, 0x0400,0x0000},


   {"",0,0,0}
};




//cheat - and write to memory that the z80 can't see

INPUTS invinputs[]=
{
   {K_COIN1,0x10001,0x01,128,0},
   {K_PL2_START,0x10001,0x02,128,0},
   {K_PL1_START,0x10001,0x04,128,0},
   {K_NO_MATCH,0x10001,0x08,128,0},
   {K_PL1_B1,0x10001,0x10,128,0},
   {K_PL1_LEFT,0x10001,0x20,128,0},
   {K_PL1_RIGHT,0x10001,0x40,128,0},
   {K_NO_MATCH,0x10001,0x80,0,0},

   {K_PL2_B1,0x10002,0x10,128,0},
   {K_PL2_LEFT,0x10002,0x20,128,0},
   {K_PL2_RIGHT,0x10002,0x40,128,0},


   {-1,-1,0,0,0}
};


INPUTS schasrcvinputs[]=
{
   {K_COIN1,0x10001,0x01,128,0}, //
   {K_PL2_START,0x10001,0x02,128,0},//
   {K_PL1_START,0x10001,0x04,128,0},//

   {K_PL1_B1,0x10001,0x10,128,0}, //
   {K_PL1_UP,0x10001,0x80,128,0}, //
   {K_PL1_DOWN,0x10001,0x08,128,0}, //
   {K_PL1_LEFT,0x10001,0x20,128,0}, //
   {K_PL1_RIGHT,0x10001,0x40,128,0},//



   {-1,-1,0,0,0}
};

INPUTS spclaserinputs[]=
{
   {K_COIN1,0x10001,0x01,128,0}, //
//   {K_PL2_START,0x10001,0x02,128,0},//
   {K_PL1_START,0x10001,0x04,128,0},//
   {K_NO_MATCH,0x10001,0x08,128,0},
   {K_NO_MATCH,0x10001,0x10,128,0},
   {K_PL1_B1,0x10001,0x10,128,0}, //
   {K_PL1_LEFT,0x10001,0x20,128,0}, //
   {K_PL1_RIGHT,0x10001,0x40,128,0},//
   {K_NO_MATCH,0x10001,0x80,128,0},
   

   {-1,-1,0,0,0}
};


INPUTS cosmoinputs[]=
{
   {K_COIN1,0x10001,0x01,128,0}, //
   {K_PL2_START,0x10001,0x02,128,0},//
   {K_PL1_START,0x10001,0x04,128,0},//
   {K_NO_MATCH,0x10001,0x08,128,0},
   {K_PL1_B1,0x10001,0x10,128,0}, //
   {K_PL1_LEFT,0x10001,0x20,128,0}, //
   {K_PL1_RIGHT,0x10001,0x40,128,0},//
   {K_NO_MATCH,0x10001,0x80,128,0},


   {K_NO_MATCH,0x10002,0x02,128,0},
   {K_NO_MATCH,0x10002,0x04,128,0},
   {K_NO_MATCH,0x10002,0x08,128,0},
   {K_PL1_B2,0x10002,0x10,128,0}, //
   {K_PL2_LEFT,0x10002,0x20,128,0}, //
   {K_PL2_RIGHT,0x10002,0x40,128,0},//
//   {K_NO_MATCH,0x10001,0x80,128,0},


   {-1,-1,0,0,0}
};


#define COSMODIPS \
   { \
   {1,0,0,inv2plin,0, \
      { \
         {DIP_LIVES,1,0, \
            { \
               {"3",0,0},{"5",0,1} \
            } \
         }, \
         {DIP_BONUS,1,0, \
            { \
               {"1000",0,8},{"1400",0,0} \
            } \
         }, \
         {"Coin Info",1,0, \
            { \
               {DIP_OFF,0,0x80},{DIP_ON,0,0} \
            } \
         } \
      } \
   }, \
   {2,0,0,0,0, \
      { \
         {DIP_CABINET,0,0, \
            { \
               {DIP_COCKTAIL,0,0},{DIP_UPRIGHT,0,1} \
            } \
         } \
      } \
   } \
   }


#define INVDIPS \
   { \
   {1,0,0,inv2plin,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1},{"5",0,2},{"6",0,3} \
            } \
         }, \
         {DIP_BONUS,0,0, \
            { \
               {"1000",0,8},{"1400",0,0} \
            } \
         }, \
         {"Coin Info",0,0, \
            { \
               {DIP_OFF,0,0x80},{DIP_ON,0,0} \
            } \
         } \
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


#define INV2DIPS \
   { \
   {1,0,0,inv2plin,0, \
      { \
         {DIP_LIVES,0,0, \
            { \
               {"3",0,0},{"4",0,1} \
            } \
         }, \
         {"Preset Mode",0,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,8} \
            } \
         }, \
         {"Coin Info",0,0, \
            { \
               {DIP_OFF,0,0x80},{DIP_ON,0,0} \
            } \
         } \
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

#define EARTHINVDIPS \
   { \
   {1,0,0,inv2plin,0, \
      { \
         {DIP_LIVES,1,0, \
            { \
               {"2",0,0},{"3",0,1} \
            } \
         }, \
         {"Pence Coinage",2,0, \
            { \
               {DIP_OFF,0,2},{DIP_ON,0,0} \
            } \
         }, \
         {DIP_CREDIT,0x80,0, \
            { \
               {"2C/1C 50p/3C",0,0},{"1C/1C 50p/5C",0,0x80} \
            } \
         } \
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


#define SPCLASERDIPS \
   { \
   {1,0,0,inv2plin,0, \
      { \
         {DIP_UNKNOWN,0x01,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x01}\
            } \
         }, \
         {DIP_UNKNOWN,0x02,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x02}\
            } \
         }, \
         {DIP_UNKNOWN,0x04,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x04}\
            } \
         }, \
         {DIP_UNKNOWN,0x08,0, \
            { \
               {DIP_OFF,0,0},{DIP_ON,0,0x08}\
            } \
         } \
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

