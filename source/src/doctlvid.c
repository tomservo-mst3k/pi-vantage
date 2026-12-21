#include "main.h"
#include "doctlvid.h"
#include "globals.h"
#include "twk.h"
#include "jrpacvid.h"


static BYTE sbuffer[16];
static BYTE sbuffer2[16];
static int *overchar;
static int dooverchar[512]=
{
   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,0,1,1,0,0,0,0,1,0,1,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,
   1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,0,0,1,1,0,1,0,0,0,0,1,0,1,0,1,1,0,0,0,0,0,0,0,0,
   1,0,1,0,0,0,0,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,0,1,1,1,0,0,1,1,1,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,
   1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
   1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
   1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
};

static int jackoverchar[512]=
{
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,1,0,0,1,1,0,1,1,1,0,0,1,1,1,0,0,1,1,0,1,1,1,1,0,0,0,
   0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
   0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0
};

static DOCASTLEOVER foreground[32*32];

static int noforeground;
static int sproff;

void initjjack(void)
{
   keycodebase=1;
   sproff=0x3800;

}

void initdocastle(void)
{
   keycodebase=1;
   sproff=0x9800;

}


void docastleint(void)
{
   mz80int(0xff);
}


void cleardocastle(void)
{
}

void docastlesetpal(pBYTE pIn)
{
   int idx,i,j;
   int bit0,bit1,bit2;

   for(idx=0;idx<256;idx++)
   {
      outportb(0x3c8,idx);
//red
      bit0=((*pIn>>5)&0x01)*0x23;
      bit1=((*pIn>>6)&0x01)*0x4b;
      bit2=((*pIn>>7)&0x01)*0x91;
      outportb(0x3c9,(bit0+bit1+bit2)>>2);
//green
      bit0=((*pIn>>2)&0x01)*0x23;
      bit1=((*pIn>>3)&0x01)*0x4b;
      bit2=((*pIn>>4)&0x01)*0x91;
      outportb(0x3c9,(bit0+bit1+bit2)>>2);
//blue
      bit1=(*pIn&0x01)*0x4b;
      bit2=((*pIn>>1)&0x01)*0x91;
      outportb(0x3c9,(bit1+bit2)>>2);
      pIn++;
	}


   for(i=0;i<32;i++)
	{
      for(j=0;j<8;j++)
		{
         collookups[0][16*i+j]=(8*i+j);
         collookups[0][16*i+j+8]=(8*i+j);
		}
	}

   for(i=0;i<32;i++)
	{
      for(j=0;j<8;j++)
		{
         collookups[1][16*i+j]=0;
         if(j!=7)
            collookups[1][16*i+j+8]=8*i+j;
         else
            collookups[1][16*i+j+8]=0;

		}
	}

   for(i=0;i<32;i++)
	{
      for(j=0;j<8;j++)
		{
         collookups[2][16*i+j+8]=8*i+j;
         collookups[2][16*i+j]=0;
		}
	}

   for(i=0;i<32;i++)
	{
      for(j=0;j<8;j++)
		{
         collookups[3][16*i+j+8]=0;
         collookups[3][16*i+j]=8*i+j;
		}
	}

}

void docastleinitvid(void)
{
   overchar=dooverchar;
}

void jjackinitvid(void)
{
   overchar=jackoverchar;
}

UINT8 docin1(void)
{
   return pBaseCode[CurrentCPU][0xc007];
}

UINT8 docastlemir(UINT32 offset,struct MemoryReadByte * mrb)
{
   return pBaseCode[CurrentCPU][offset-0x80];
}

UINT8 docastlemir2(UINT32 offset,struct MemoryReadByte * mrb)
{
   return pBaseCode[CurrentCPU][offset-0x800];
}

void docastlesharedw(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb)
{
   int work=offset-mwb->lowAddr;
   sbuffer[work]=value;
   if(work==8)
      CPURunning[0]=TRUE;

}

UINT8 docastlesharedr(UINT32 offset,struct MemoryReadByte * mrb)
{
   return sbuffer[offset-mrb->lowAddr];
}

UINT8 docastlesharedr1(UINT32 offset,struct MemoryReadByte * mrb)
{
   return sbuffer2[offset-mrb->lowAddr];
}

void docastlesharedw1(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb)
{
   int work=offset-mwb->lowAddr;

   sbuffer2[work]=value;
   if(work==8)
	{
      CPURunning[0]=FALSE;
      mz80ReleaseTimeslice();
	}

}


void docastlenmi(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb)
{
   causenmi(1);
}


void docastleupdscreen(void)
{
   int x,y,prey,xx;
   pBYTE pWork;
   pBYTE pWork2;
   int col,spr,dirt,predirt;
   int idx,drawn,spidx;
   noforeground=0;

   if(realorient)
   {
      if(FlipScreen)
      {
         pWork=&pCode[0xb000];
         pWork2=&pCode[0xb400];

         idx=0;
         for(y=0;y<28;y++)
         {
            prey=(y<<3);
            pWork++;
            pWork2++;
            for(x=1;x<32;x++,pWork++,pWork2++,idx++)
            {
               spr=*pWork;
               spr|=(*pWork2&0x20)<<3;
               xx=(x<<3);

               dispchar(xx,prey,spr,((*pWork2)&0x1f));
               if(overchar[spr])
               {
                  foreground[noforeground].x=xx;
                  foreground[noforeground].y=prey;
                  foreground[noforeground].col=((*pWork2)&0x1f);
                  foreground[noforeground++].code=spr|0x200;
               }
            }
         }

         pWork=&pCode[sproff];
         for(idx=0;idx<0x200;idx+=4)
         {
            int sx,sy,flipx,flipy,code,color,attr;

            sx=pWork[idx+1];
            sy=pWork[idx];
            if(sx&&sy)
            {
               code=pWork[idx+3];
               attr=pWork[idx+2];
               color=attr&0x1f;
               flipx=!(attr&0x40);
               flipy=!(attr&0x80);
               sprblit(sx,sy,code,color,flipx,flipy);
            }
         }
      }
      else
      {
         pWork=&pCode[0xb000];
         pWork2=&pCode[0xb400];

         idx=0;
         for(y=0;y<28;y++)
         {
            prey=248-(y<<3);
            pWork++;
            pWork2++;
            for(x=1;x<32;x++,pWork++,pWork2++,idx++)
            {
               spr=*pWork;
               spr|=(*pWork2&0x20)<<3;
               xx=256-(x<<3);

               dispchar(xx,prey,spr,((*pWork2)&0x1f));
               if(overchar[spr])
               {
                  foreground[noforeground].x=xx;
                  foreground[noforeground].y=prey;
                  foreground[noforeground].col=((*pWork2)&0x1f);
                  foreground[noforeground++].code=spr|0x200;
               }
            }
         }

         pWork=&pCode[sproff];
         for(idx=0;idx<0x200;idx+=4)
         {
            int sx,sy,flipx,flipy,code,color,attr;

            sx=248-pWork[idx+1];
            sy=240-pWork[idx];
            if(sx<240&&sy<240)
            {
               code=pWork[idx+3];
               attr=pWork[idx+2];
               color=attr&0x1f;
               flipx=attr&0x40;
               flipy=attr&0x80;
               sprblit(sx,sy,code,color,flipx,flipy);
            }
         }
      }
   }
   else
   {
      if(FlipScreen)
      {
         pWork=&pCode[0xb000];
         pWork2=&pCode[0xb400];

         idx=0;
         for(y=0;y<28;y++)
         {
            prey=255-(y<<3);
            pWork++;
            pWork2++;
            for(x=1;x<32;x++,pWork++,pWork2++,idx++)
            {
               spr=*pWork;
               spr|=(*pWork2&0x20)<<3;
               xx=(x<<3)+8;

               dispchar(prey,xx,spr,((*pWork2)&0x1f));
               if(overchar[spr])
               {
                  foreground[noforeground].x=prey;
                  foreground[noforeground].y=xx;
                  foreground[noforeground].col=((*pWork2)&0x1f);
                  foreground[noforeground++].code=spr|0x200;
               }
            }
         }

         pWork=&pCode[sproff];
         for(idx=0;idx<0x200;idx+=4)
         {
            int sx,sy,flipx,flipy,code,color,attr;

            sx=pWork[idx+1];
            sy=pWork[idx];
            if(sx&&sy)
            {
               code=pWork[idx+3];
               attr=pWork[idx+2];
               color=attr&0x1f;
               flipx=!(attr&0x40);
               flipy=!(attr&0x80);
               sprblit(248-sy,sx+8,code,color,flipy,flipx);
            }
         }
      }
      else
      {
         pWork=&pCode[0xb000];
         pWork2=&pCode[0xb400];

         idx=0;
         for(y=0;y<28;y++)
         {
            prey=(y<<3)+7;
            pWork++;
            pWork2++;
            for(x=1;x<32;x++,pWork++,pWork2++,idx++)
            {
               spr=*pWork;
               spr|=(*pWork2&0x20)<<3;
               xx=256-(x<<3);
               col=((*pWork2)&0x1f);
               dispchar(prey,xx,spr,col);
               if(overchar[spr])
               {
                  foreground[noforeground].x=prey;
                  foreground[noforeground].y=xx;
                  foreground[noforeground].col=col;
                  foreground[noforeground++].code=spr|0x200;
               }
            }
         }

         pWork=&pCode[sproff];
         for(idx=0;idx<0x200;idx+=4)
         {
            int sx,sy,flipx,flipy,code,color,attr;

            sx=pWork[idx+1];
            sy=pWork[idx];
            if(sx&&sy)
            {
               code=pWork[idx+3];
               attr=pWork[idx+2];
               color=attr&0x1f;
               flipx=attr&0x40;
               flipy=attr&0x80;
               sprblit(sy+7,248-sx,code,color,flipy,flipx);
            }
         }
      }
   }
   for(idx=0;idx<noforeground;idx++)
      disptranschar2(foreground[idx].x,foreground[idx].y,foreground[idx].code,foreground[idx].col);

}

UINT8 docastle_flipscreen_off_r(UINT32 offset,struct MemoryReadByte * mrb)
{
   struct MemoryWriteByte mwb;
   flipscreenw(offset,0,&mwb);
   return 0x00;
}

UINT8 docastle_flipscreen_on_r(UINT32 offset,struct MemoryReadByte * mrb)
{
   struct MemoryWriteByte mwb;
   flipscreenw(offset,1,&mwb);
   return 0x02;
}

void docastle_flipscreen_off_w(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb)
{
   flipscreenw(offset,0,mwb);
}

void docastle_flipscreen_on_w(UINT32 offset,UINT8 value,struct MemoryWriteByte * mwb)
{
   flipscreenw(offset,1,mwb);
}

