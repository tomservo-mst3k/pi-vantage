#ifndef _PHNX_MEM_H_
#define _PHNX_MEM_H_

struct MemoryWriteByte PhoenixWrite[] =
{
   {0x0000,0x3fff,romwrite,NULL},
   {0x4000,0x4bff,phoenixvidw,NULL},
   {0x5000,0x53ff,phoenixvbankw,NULL},
   {0x5800,0x5bff,phoenixbscrollw,NULL},
   {0x6000,0x63ff,phoenixsndaw,NULL},
   {0x6800,0x6bff,phoenixsndbw,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte PhoenixRead[] =
{
   {0x4000,0x4fff,phoenixvidr,NULL},
   {0x7000,0x73ff,phnxinp,NULL},
   {0x7800,0x7bff,dip1,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};

#endif
