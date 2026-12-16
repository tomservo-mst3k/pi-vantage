#ifndef _PYAN_MEM_H_
#define _PYAN_MEM_H_

struct MemoryWriteByte PooyanWrite[] =
{
   {0x0000,0x7fff,romwrite,NULL},
   {0xa000,0xa000,romwrite,NULL},
   {0xa100,0xa100,sound_command_w,NULL},
   {0xa181,0xa181,pooyansndirq,NULL},
   {0xa187,0xa187,ivflipscreenw,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte PooyanRead[] =
{
   {0xa000,0xa000,dip2,NULL},
   {0xa0e0,0xa0e0,dip1,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryWriteByte PooyanWriteSound[] =
{
   {0x0000,0x1fff,romwrite,NULL},
   {0x4000,0x4000,memAY8910_write_port_0_w,NULL},
   {0x5000,0x5000,memAY8910_control_port_0_w,NULL},
   {0x6000,0x6000,memAY8910_write_port_1_w,NULL},
   {0x7000,0x7000,memAY8910_control_port_1_w,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};

struct MemoryReadByte PooyanReadSound[] =
{
   {0x4000,0x4000,pyanAY8910_read_port_0_r,NULL},
   {0x6000,0x6000,pyanAY8910_read_port_1_r,NULL},
   {(UINT32)0xffffffff,     (UINT32)0xfffffff, NULL,NULL}
};


#endif
