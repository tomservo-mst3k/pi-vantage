#include "main.h"
#include "globals.h"
#include "1942snd.h"


static struct AY8910interface interface =
{
   2,
   1500000,
   { 8,8},
   {2,2},
	{ 0 },
	{ 0 },
	{ 0 },
	{ 0 }
};

void _1943sndinit(void)
{
   YM2203_sh_start(&interface);
}

UINT8 _1943latchread(UINT32 offset, struct MemoryReadByte *mrb)
{
   return sndlatchread();
}

void _1943sndint(void)
{
   mz80int(0xff);
}


