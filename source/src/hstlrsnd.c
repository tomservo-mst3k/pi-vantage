
static struct AY8910interface interface =
{
   1,
   1789750,
   {15},
   {0},
   { sound_command_r },
   { scramble_portB_r },
   { 0 },
   { 0 }
};

static struct AY8910interface hustler_ay8910_interface =
{
	1,	/* 1 chip */
	14318000/8,	/* 1.78975 Mhz */
	{ 80 },
	{ soundlatch_r },
	{ frogger_portB_r },
	{ 0 },
	{ 0 }
};
