#ifndef _GUNSMOKE_MEM_H_
#define _GUNSMOKE_MEM_H_



struct MemoryWriteByte GSmokeWrite[] =
{
   {0xc800,0xc800,sound_command_w,NULL},
   {0xc804,0xc804,gsmokebank,NULL},
   {0xc807,0xc807,romwrite,NULL},
   {0xd000,0xd7ff,ramwrite,NULL},

   {0xe000,0xe7ff,ramwrite,NULL},

   {0xe840,0xe97b,ramwrite,NULL},

   {0xe980,0xffff,ramwrite,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};



struct MemoryReadByte GSmokeRead[] =
{
   {0xc000,0xc002,ramread,NULL},
   {0xc003,0xc003,dip1,NULL},
   {0xc004,0xc004,dip2,NULL},
   {0xc4c9,0xc4cb,gsmokeprot,NULL},
   {0xd000,0xd7ff,ramread,NULL},
   {0xe000,0xe7ff,ramread,NULL},

   {0xe840,0xe97b,ramread,NULL},

   {0xe980,0xffff,ramread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};



struct MemoryReadByte GSmokesndread[] =
{
   {0xc800,0xc800,_1942latchread,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};





struct MemoryWriteByte GSmokesndwrite[] =
{
   {0xe000,0xe000,memYM2203_control_port_0_w,NULL},
   {0xe001,0xe001,memYM2203_write_port_0_w,NULL},
   {0xe002,0xe002,memYM2203_control_port_1_w,NULL},
   {0xe003,0xe003,memYM2203_write_port_1_w,NULL},
   {(UINT32)0xffffffff,(UINT32)0xfffffff, NULL,NULL}
};


#endif
