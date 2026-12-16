#include "main.h"
#include "globals.h"
#include "doctlsnd.h"

static struct SN76496interface sn76496_interface =
{
	4,	/* 4 chips */
	{ 4000000, 4000000, 4000000, 4000000 },	/* 4 Mhz? */
	{ 25, 25, 25, 25 }
};

void initdocastlesnd(void)
{
   SN76496_sh_start(&sn76496_interface);
}


