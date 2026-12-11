#include <math.h>
#include "main.h"
#include "globals.h"

short *buf[MAX_2203];      /* r10: 16-bit */
static int numchips;
static int updpos[MAX_2203];
static int updlast[MAX_2203];
static int ayvol[MAX_2203];
static int ayvolshift[MAX_8910];
static int aysamples;


static int stream[MAX_2203];

static const struct YM2203interface *intf;

static void *Timer[MAX_2203][2];


/* Timer overflow callback from timer.c */
static void timer_callback_2203(int param)
{
	int n=param&0x7f;
	int c=param>>7;

	Timer[n][c] = 0;
	YM2203TimerOver(n,c);
}

/* update request from fm.c */
void YM2203UpdateRequest(int chip)
{
   int work,updlen;
   if(soundcard==0)
      return;


//get ticks this frame
   work=SAMPLESSOFAR;

//update since last
   updlen=work-updlast[chip];
   if(updlen>32)
   {
      YM2203UpdateOne(chip,buf[chip]+updpos[chip],updlen);   /* r10: was buf[chip], overwriting the start */
//update position
      updpos[chip]+=updlen;
//store this tick
      updlast[chip]=work;
   }

}

/* TimerHandler from fm.c */
static void TimerHandler(int n,int c,int count,double stepTime)
{
#ifdef XXX
	if( count == 0 )
	{	/* Reset FM Timer */
		if( Timer[n][c] )
		{
	 		timer_remove (Timer[n][c]);
			Timer[n][c] = 0;
		}
	}
	else
	{	/* Start FM Timer */
		double timeSec = (double)count * stepTime;

		if( Timer[n][c] == 0 )
		{
			Timer[n][c] = timer_set (timeSec , (c<<7)|n, timer_callback_2203 );
		}
	}
#endif
}


static void FMTimerInit( void )
{
	int i;

	for( i = 0 ; i < MAX_2203 ; i++ )
	{
		Timer[i][0] = Timer[i][1] = 0;
	}
}

int YM2203_sh_start(const struct AY8910interface *intf)
{
	int i;
	int chip;

   if (AY8910_sh_start(intf)) return 1;

   numchips=intf->num;
   aysamples=actsamples;



	/* Timer Handler set */
	FMTimerInit();
	/* stream system initialize */
   for(chip=0;chip<intf->num;chip++)
	{
		int volume;
      //volume = intf->mixing_level[i]>>16; /* high 16 bit */
      volume=intf->vol[chip];
      ayvol[chip]=volume-2;
      buf[chip]=myalloc(aysamples*sizeof(short));
      updpos[chip]=0;
      updlast[chip]=0;
	}
	/* Initialize FM emurator */
   if (YM2203Init(intf->num,intf->baseclock,samplerate,TimerHandler) == 0)
	{
		/* Ready */
		return 0;
	}
	/* error */
	/* stream close */
	return 1;
}

void YM2203_sh_stop(void)
{
	YM2203Shutdown();
}

void YM2203_sh_update(void)
{
   int i;

   if(soundcard==0)
      return;

   AY8910_sh_update();

   for(i=0;i<numchips;i++)
   {
      YM2203UpdateOne(i,buf[i]+updpos[i],aysamples-updpos[i]);   /* r10: was buf[i] */
      /* r10: FM after the chips' AY channels (streams 0..3n-1); it used to
         share streams 0 and 1 with the first chip's AY channels A and B */
      playstreamedsample(numchips*3+i,buf[i],aysamples,ayvol[i]);
      updpos[i]=0;
      updlast[i]=0;
   }
}

void YM2203_sh_reset(void)
{
	int i;

	for (i = 0;i < intf->num;i++)
		YM2203ResetChip(i);
}



int YM2203_status_port_0_r(int offset) { return YM2203Read(0,0); }
int YM2203_status_port_1_r(int offset) { return YM2203Read(1,0); }
int YM2203_status_port_2_r(int offset) { return YM2203Read(2,0); }
int YM2203_status_port_3_r(int offset) { return YM2203Read(3,0); }
int YM2203_status_port_4_r(int offset) { return YM2203Read(4,0); }

int YM2203_read_port_0_r(int offset) { return YM2203Read(0,1); }
int YM2203_read_port_1_r(int offset) { return YM2203Read(1,1); }
int YM2203_read_port_2_r(int offset) { return YM2203Read(2,1); }
int YM2203_read_port_3_r(int offset) { return YM2203Read(3,1); }
int YM2203_read_port_4_r(int offset) { return YM2203Read(4,1); }

void memYM2203_control_port_0_w(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   YM2203Write(0,0,value);
}

void memYM2203_write_port_0_w(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   YM2203Write(0,1,value);
}

void memYM2203_control_port_1_w(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   YM2203Write(1,0,value);
}

void memYM2203_write_port_1_w(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   YM2203Write(1,1,value);
}

void YM2203_control_port_0_w(int offset,int data)
{
	YM2203Write(0,0,data);
}
void YM2203_control_port_1_w(int offset,int data)
{
	YM2203Write(1,0,data);
}
void YM2203_control_port_2_w(int offset,int data)
{
	YM2203Write(2,0,data);
}
void YM2203_control_port_3_w(int offset,int data)
{
	YM2203Write(3,0,data);
}
void YM2203_control_port_4_w(int offset,int data)
{
	YM2203Write(4,0,data);
}

void YM2203_write_port_0_w(int offset,int data)
{
	YM2203Write(0,1,data);
}
void YM2203_write_port_1_w(int offset,int data)
{
	YM2203Write(1,1,data);
}
void YM2203_write_port_2_w(int offset,int data)
{
	YM2203Write(2,1,data);
}
void YM2203_write_port_3_w(int offset,int data)
{
	YM2203Write(3,1,data);
}
void YM2203_write_port_4_w(int offset,int data)
{
	YM2203Write(4,1,data);
}
