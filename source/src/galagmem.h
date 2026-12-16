#ifndef _GALAGA_MEM_H_
#define _GALAGA_MEM_H_

struct MemoryWriteByte GalagaWrite[] =
{

   {0x0000,0x3fff,romwrite,NULL},
   {0x6820,0x6820,galaginten1,NULL},
   {0x6822,0x6822,galaginten3,NULL},
   {0x6823,0x6823,galagahaltw,NULL},
   {0x6830,0x6830,romwrite,NULL},
   {0x7000,0x700f,galagacustw,NULL},
   {0x7100,0x7100,galagacustcmdw,NULL},
   {0xa007,0xa007,flipscreenw,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryReadByte GalagaRead[] =
{
   {0x6800,0x6807,galagadswr,NULL},
   {0x7100,0x7100,galagacustcmdr,NULL},
   {0x7000,0x700f,galagacustr,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryWriteByte GalagaWrite2[] =
{
   {0x0000,0x1fff,romwrite,NULL},
   {0x6821,0x6821,galaginten2,NULL},
   {0x8000,THING,galagasharew,NULL},
   {(THING+THING2),0x9fff,galagasharew,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte GalagaRead2[] =
{
   {0x6800,0x6807,galagadswr,NULL},
   {0x8000,THING,galagasharer,NULL},
   {(THING+THING2),0x9fff,galagasharer,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryWriteByte GalagaWrite3[] =
{
   {0x0000,0x1fff,romwrite,NULL},
   {0x6822,0x6822,galaginten3,NULL},
   {0x6800,0x681f,namcosndw,NULL},
   {0x8000,THING,galagasharew,NULL},
   {(THING+THING2),0x9fff,galagasharew,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryReadByte GalagaRead3[] =
{
   {0x6800,0x6807,galagadswr,NULL},
   {0x8000,THING,galagasharer,NULL},
   {(THING+THING2),0x9fff,galagasharer,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

#endif
