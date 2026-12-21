#include "main.h"
#include "globals.h"
#include "vanvnsnd.h"

static struct SN76496interface sn76496_interface =
{
	2,
	{ 1789750, 1789750 },	/* 1.78975 Mhz ? */
   { 100, 100 }
};

void initvanvansnd(void)
{
   SN76496_sh_start(&sn76496_interface);
}

