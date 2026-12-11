#include "main.h"
#include "globals.h"
#include "mrdosnd.h"

static struct SN76496interface sn76496_interface =
{
	2,	/* 2 chips */
	{ 4000000, 4000000 },	/* 4 MHz */
	{ 50, 50 }
};

void initmrdosnd(void)
{
   SN76496_sh_start(&sn76496_interface);
}
