#include "main.h"
#include "globals.h"

static struct AY8910interface interface =
{
   3,
   1500000,
   { 7, 7, 7 },
   { 2,2,2},
	{ 0 },
	{ 0 },
	{ 0 },
	{ 0 }
};


void initbjsnd(void)
{
   AY8910_sh_start(&interface);
}

void bjsndint(void)
{
   mz80nmi();
}

UINT8 bjsndread(UINT32 offset, struct MemoryReadByte *mrb)
{
   return sound_command_r();
}

