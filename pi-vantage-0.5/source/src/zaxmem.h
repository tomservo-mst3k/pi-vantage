#ifndef _ZAX_MEM_H_
#define _ZAX_MEM_H_

struct MemoryWriteByte zaxWrite[] =
{
   {0xc006,0xc006,ivflipscreenw,NULL},
   {0xff3c,0xff3e,zaxsoundw,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte zaxRead[] =
{
   {0xc002,0xc002,dip1,NULL},
   {0xc003,0xc003,dip2,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

#endif
