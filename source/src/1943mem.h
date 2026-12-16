#ifndef _1943_MEM_H_
#define _1943_MEM_H_

#define  THING1943   0xe800

struct MemoryWriteByte _1943Write[] =
{
   {0xc800,0xc800,sound_command_w,NULL},
   {0xc804,0xc804,_1943bank,NULL},
   {0xc807,0xc807,romwrite,NULL},
   {0xd000,0xd7ff,ramwrite,NULL},
   {0xe000,0xe7ff,ramwrite,NULL},
   {0xe840,0xffff,ramwrite,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte _1943Read[] =
{
   {0xc000,0xc002,ramread,NULL},
   {0xc003,0xc003,dip1,NULL},
   {0xc004,0xc004,dip2,NULL},
   {0xc007,0xc007,_1943prot,NULL},
   {0xd000,0xd7ff,ramread,NULL},
   {0xe000,0xe7ff,ramread,NULL},
   {0xe840,0xffff,ramread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


/* TKO Tommy (pi-VAntAGE 0.4): the 1943 board plus a trackball, read as
   two free-running 8-bit counters like an arcade trackball board's:
   c005 across, c006 down (screen directions). */
UINT8 vt_tball_port(UINT32 offset, struct MemoryReadByte *mrb);
struct MemoryReadByte _tkotommyRead[] =
{
   {0xc000,0xc002,ramread,NULL},
   {0xc003,0xc003,dip1,NULL},
   {0xc004,0xc004,dip2,NULL},
   {0xc005,0xc006,vt_tball_port,NULL},
   {0xc007,0xc007,_1943prot,NULL},
   {0xd000,0xd7ff,ramread,NULL},
   {0xe000,0xe7ff,ramread,NULL},
   {0xe840,0xffff,ramread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


struct MemoryReadByte _1943sndread[] =
{
   {0xc800,0xc800,_1942latchread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};

struct MemoryWriteByte _1943sndwrite[] =
{
//   {0x0000,0x7fff,romwrite,NULL},
   {0xe000,0xe000,memYM2203_control_port_0_w,NULL},
   {0xe001,0xe001,memYM2203_write_port_0_w,NULL},
   {0xe002,0xe002,memYM2203_control_port_1_w,NULL},
   {0xe003,0xe003,memYM2203_write_port_1_w,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};
#endif
