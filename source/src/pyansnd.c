#include "main.h"
#include "globals.h"
#include "scramsnd.h"

struct AY8910interface ayinterface =
{
   2,
   14318180/8,
   { 15,15},
   {0,0},
   { sound_command_r },
   { scramble_portB_r },
	{ 0 },
	{ 0 }
};


void initpyansnd(void)
{
   AY8910_sh_start(&ayinterface);
}

UINT8 pyanAY8910_read_port_0_r(UINT32 offset, struct MemoryReadByte *mrb)
{
   return AY8910Read(0);
}

UINT8 pyanAY8910_read_port_1_r(UINT32 offset, struct MemoryReadByte *mrb)
{
   return AY8910Read(0);
}

