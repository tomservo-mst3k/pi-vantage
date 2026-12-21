#ifndef _AMD_MEM_H_
#define _AMD_MEM_H_


struct MemoryWriteByte AmidarWrite[] =
{
   {0x0000,0x3fff,romwrite,NULL},
   {0xa010,0xa010,flipscreenw,NULL},
   {0xb800,0xb800,sound_command_w,NULL},
   {0xb810,0xb810,scramsndirq,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte AmidarRead[] =
{
   { 0xb010,0xb010,dip1,NULL},
   { 0xb020,0xb020,dip2,NULL},
   { 0xb820,0xb820,dip3,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryWriteByte AmidarSndWrite[] =
{
   {0x9000,0x9fff,scramfiltw,NULL},          /* r10: RC filters */
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte AmidarSndRead[] =
{
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


#endif
