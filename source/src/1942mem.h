#ifndef _1942_MEM_H_
#define _1942_MEM_H_

struct MemoryWriteByte _1942Write[] =
{
   {0xc806,0xc806,_1942bank,NULL},
   {0xc800,0xc800,sound_command_w,NULL},
   {0xc804,0xc804,_1942flip,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte _1942Read[] =
{
   {0x8000,0xbfff,_1942bankread,NULL},
   {0xc003,0xc003,dip1,NULL},
   {0xc004,0xc004,dip2,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};

struct MemoryReadByte _1942sndread[] =
{
   {0x6000,0x6000,_1942latchread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};

struct MemoryWriteByte _1942sndwrite[] =
{
   {0x0000,0x3fff,romwrite,NULL},
   {0x8000,0x8000,memAY8910_control_port_0_w,NULL},
   {0x8001,0x8001,memAY8910_write_port_0_w,NULL},
   {0xc000,0xc000,memAY8910_control_port_1_w,NULL},
   {0xc001,0xc001,memAY8910_write_port_1_w,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};

#endif
