#ifndef _MRDO_MEM_H_
#define _MRDO_MEM_H_


struct MemoryWriteByte MrDoWrite[] =
{
   {0x0000,0x7fff,romwrite,NULL},
   {0x9800,0x9800,flipscreenw,NULL},
   {0x9801,0x9801,SN76496_0_w,NULL},
   {0x9802,0x9802,SN76496_1_w,NULL},
   {0xf800,0xffff,mrdoscroll,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte MrDoRead[] =
{
   {0x9803,0x9803,mrdoprot,NULL},
   {0xa002,0xa002,dip1,NULL},
   {0xa003,0xa003,dip2,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

#endif
