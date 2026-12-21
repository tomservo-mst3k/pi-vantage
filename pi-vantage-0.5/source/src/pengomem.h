#ifndef _PENGO_MEM_H_
#define _PENGO_MEM_H_

struct MemoryWriteByte PengoUWrite[] =
{
   {0x0000,0x7fff,romwrite,NULL},
   {0x8000,0x83ff,pacvideowrite,NULL},
   {0x8400,0x87ff,paccolwrite,NULL},
   {0x9042,0x9042,romwrite,NULL},
   {0x9043,0x9043,flipscreenw,NULL},
   {0x9044,0x9046,romwrite,NULL},
   {0x9000,0x901f,namcosndw,NULL},
   {0x9047,0x9047,pengogfxbankw,NULL},
   {0x9070,0x9070,romwrite,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte PengoURead[] =
{
   {0x9000,0x903f,dip2,NULL},
   {0x9040,0x907f,dip1,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};



#endif
