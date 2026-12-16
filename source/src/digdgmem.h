#ifndef _DIGDUG_MEM_H_
#define _DIGDUG_MEM_H_

// TODO
struct MemoryWriteByte DigDugWrite[] =
{
   {0x0000,0x3fff,romwrite,NULL},
   {0x6820,0x6820,galaginten1,NULL},
   {0x6821,0x6821,galaginten2,NULL},
   {0x6822,0x6822,galaginten3,NULL},
   {0x6823,0x6823,galagahaltw,NULL},

   {0x6830,0x6830,romwrite,NULL},

   {0x7000,0x700f,galagacustw,NULL},
   {0x7100,0x7100,galagacustcmdw,NULL},

   {0x8000,THING,galagasharew,NULL},
   {(THING+THING2),0x9fff,galagasharew,NULL},
   {0xa007,0xa007,flipscreenw,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte DigDugRead[] =
{
   {0x6800,0x6807,galagadswr,NULL},
   {0x7100,0x7100,galagacustcmdr,NULL},
   {0x7000,0x700f,galagacustr,NULL},
   {0x8000,THING,galagasharer,NULL},
   {(THING+THING2),0x9fff,galagasharer,NULL},

   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

// TODO
struct MemoryWriteByte DigDugWrite2[] =
{
   {0x0000,0x1fff,romwrite,NULL},
   {0x6821,0x6821,galaginten2,NULL},
   {0x8000,THING,galagasharew,NULL},
   {(THING+THING2),0x9fff,galagasharew,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

// TODO
struct MemoryReadByte DigDugRead2[] =
{
//   {0x6800,0x6807,galagadswr,NULL},
   {0x8000,THING,galagasharer,NULL},
   {(THING+THING2),0x9fff,galagasharer,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

// TODO
struct MemoryWriteByte DigDugWrite3[] =
{
   {0x0000,0x0fff,romwrite,NULL},
   {0x6800,0x681f,namcosndw,NULL},
   {0x6822,0x6822,galaginten3,NULL},
   {0x8000,THING,galagasharew,NULL},
   {(THING+THING2),0x9fff,galagasharew,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

// TODO
struct MemoryReadByte DigDugRead3[] =
{
//   {0x6800,0x6807,galagadswr,NULL},
   {0x8000,THING,galagasharer,NULL},
   {(THING+THING2),0x9fff,galagasharer,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

#endif
