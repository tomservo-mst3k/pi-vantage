#include "main.h"
#include "globals.h"
#include "1942snd.h"


static struct AY8910interface interface =
{
   2,
   1500000,
   { 10,10},
   {1,1},
	{ 0 },
	{ 0 },
	{ 0 },
	{ 0 }
};

void _1942sndinit(void)
{
   AY8910_sh_start(&interface);
}

UINT8 _1942latchread(UINT32 offset, struct MemoryReadByte *mrb)
{
   return sndlatchread();
}

void _1942sndint(void)
{
   mz80int(0xff);
}


