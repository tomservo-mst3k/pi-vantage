#ifndef _JRPAC_MEM_H_
#define _JRPAC_MEM_H_

struct MemoryWriteByte JrPacWrite[] =
{
   {0x0000,0x3fff,romwrite,NULL},
   {0x5000,0x5000,pacintenablew,NULL},
   {0x5003,0x5003,flipscreenw,NULL},
   {0x5040,0x505f,namcosndw,NULL},
   {0x5073,0x5073,jrpacprior,NULL},
   {0x5074,0x5074,jrpaccharbank,NULL},
   {0x5075,0x5075,jrppacsrpitebank,NULL},
   {0x50c0,0x50c0,romwrite,NULL},
   {0x8000,0xdfff,romwrite,NULL},

   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};
struct MemoryReadByte JrPacRead[] =
{
   {0x5000,0x503f,dip1,NULL},
   {0x5040,0x507f,dip2,NULL},
   {0x5080,0x50bf,dip3,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


#endif
