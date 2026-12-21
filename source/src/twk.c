#include "main.h"
#include "globals.h"
#include "twk.h"
#include "twk_lc.h"



int scr_x_size;
int scr_y_size;
//general
extern int scanlines;
extern int arcade;
extern int scrolling;
extern int scale;
extern int crop;
//vesa
extern unsigned long lb_linear;
extern int lb_segment;
extern MODEINFO modeinfo;

int finalmode;
int sdirt0;
int sdirt1;
int sdirt2;
int sdirt3;
int sdummy;

int dsize;
int ddestoffset;
int dsrcoffset;
int *dpage[5];
int dyoff;
int scrollingpos=0;
static int pan;
static int pandir;

pBYTE tweakedmode;

int scaletrip;
int *pscale;

static BYTE mode_256x240[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x55,0x3f,0x40,0x83,0x49,0xe,0x42,0xba,0x0,0x41,
//3d4 10h - 17h
   0x9,0xa1,0xdf,0x20,0x40,0xe6,0xd,0xa3,
//3c4 1,4
   0x1,0xe,
//3ce 5,6
   0x40,0x5,
//3c0 10h,13h
   0x41,0x0,
};

static BYTE mode_256x240_scan[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x55,0x3f,0x40,0x95,0x49,0x13,0x21,0x05,0x00,0x40,
//3d4 10h - 17h
   0x02,0xa4,0xef,0x20,0x40,0xf0,0x05,0xa3,
//3c4 1,4
   0x01,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};

static BYTE mode_256x240_arcade[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5d,0x3f,0x40,0x93,0x47,0x11,0x09,0x11,0x00,0x40,
//3d4 10h - 17h
   0xf2,0xa4,0xef,0x20,0x40,0xf1,0xf6,0xa3,
//3c4 1,4
   0x09,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};


static BYTE mode_240x256[]=
{
//3c2
   0xe7,
//3d4 0 - 9
   0x67,0x3b,0x3c,0x9b,0x4e,0x19,0x1c,0xb2,0x00,0x61,
//3d4 10h - 17h
   0x04,0xa6,0xff,0x1e,0x40,0x01,0x08,0xa3,
//3c4 1,4
   0x01,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};


static BYTE mode_240x256_scan[]=
{
//3c2
   0xe7,
//3d4 0 - 9
   0x65,0x3b,0x3c,0x9f,0x4c,0x92,0x14,0xd,0x0,0x40,
//3d4 10h - 17h
   0x0,0xa8,0xff,0x1e,0x40,0x0,0x2,0xa3,
//3c4 1,4
   0x1,0xe,
//3ce 5,6
   0x40,0x5,
//3c0 10h,13h
   0x41,0x0,
};



static BYTE mode_256x256_arcade[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5d,0x3f,0x40,0x93,0x47,0x11,0x17,0x1d,0x00,0x40,
//3d4 10h - 17h
   0x00,0xa2,0xff,0x20,0x40,0x00,0x04,0xa3,
//3c4 1,4
   0x09,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};

static BYTE mode_288x224[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5e,0x47,0x48,0x8b,0x50,0x15,0xe,0x3e,0x0,0x41,
//3d4 10h - 17h
   0xd9,0xa1,0xbf,0x24,0x40,0xc2,0xdd,0xa3,
//3c4 1,4
   0x1,0xe,
//3ce 5,6
   0x40,0x5,
//3c0 10h,13h
   0x41,0x0,

};

static BYTE mode_288x224_scan[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5c,0x47,0x48,0x8b,0x4e,0x13,0xc,0x1,0x0,0x40,
//3d4 10h - 17h
   0xea,0xa2,0xdf,0x24,0x40,0xe3,0xed,0xa3,
//3c4 1,4
   0x1,0xe,
//3ce 5,6
   0x40,0x5,
//3c0 10h,13h
   0x41,0x0,
};


static BYTE mode_288x224_arcade[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5d,0x47,0x48,0x98,0x4c,0x16,0x09,0x11,0x00,0x40,
//3d4 10h - 17h
   0xeb,0xad,0xdf,0x24,0x40,0xe1,0xef,0xa3,
//3c4 1,4
   0x09,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};

static BYTE mode_224x288[]=
{
//3c2
   0xe7,
//3d4 0 - 9
   0x5e,0x37,0x38,0x96,0x49,0x14,0x4d,0xf0,0x00,0x61,
//3d4 10h - 17h
   0x40,0xa2,0x3f,0x1c,0x40,0x40,0x44,0xa3,
//3c4 1,4
   0x01,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};



static BYTE mode_224x288_scan[]=
{
//3c2
   0xe7,
//3d4 0 - 9
   0x5d,0x37,0x38,0x9b,0x47,0x8d,0x2b,0xf,0x0,0x40,
//3d4 10h - 17h
   0x20,0xa8,0x1f,0x1c,0x40,0x20,0x23,0xa3,
//3c4 1,4
   0x1,0xe,
//3ce 5,6
   0x40,0x5,
//3c0 10h,13h
   0x41,0x0,
};

static BYTE mode_224x288_arcade[]=
{
//3c2
   0xe3,
//3d4 0 - 9
   0x5d,0x37,0x38,0x8e,0x42,0x0c,0x38,0x1f,0x00,0x40,
//3d4 10h - 17h
   0x21,0xa3,0x1f,0x1c,0x40,0x21,0x25,0xa3,
//3c4 1,4
   0x09,0x0e,
//3ce 5,6
   0x40,0x05,
//3c0 10h,13h
   0x41,0x00
};

static pBYTE twkmodes[]=
{
   mode_256x240,mode_256x240_scan,mode_256x240_arcade,
   mode_240x256,mode_240x256_scan,mode_256x256_arcade,
   mode_288x224,mode_288x224_scan,mode_288x224_arcade,
   mode_224x288,mode_224x288_scan,mode_224x288_arcade
};

static TWEAKVAL tweakvalues[]=
{
   {"256x240",0,0,0x55,0x42},{"256x240scan",0,0,0x55,0x21},{"256x240arcade",0,0,0x5d,0x09},
   {"240x256",0,0,0x67,0x1c},{"240x256scan",0,0,0x65,0x14},{"256x256arcade",0,0,0x5d,0x17},
   {"288x224",0,0,0x5e,0x0e},{"288x224scan",0,0,0x5c,0x0c},{"288x224arcade",0,0,0x5d,0x09},
   {"224x288",0,0,0x5e,0x4d},{"224x288scan",0,0,0x5d,0x2b},{"224x288arcade",0,0,0x5d,0x38},
   {"",-999,-999,0,0}
};

static int sxsizes[]={256,256,256,240,240,256,288,288,288,224,224,224};
static int sysizes[]={240,240,249,256,256,256,224,224,288,288,288};


void choosetweakmode(int mode)
{

   int i;
   if(crop)
      scale=0;

   if((scale|scrolling|crop)&&mode==9)
   {
      pBoard->boardScreen[realorient].xscroff+=16;
      pBoard->boardScreen[realorient].ysize=256;
      pBoard->dirtyblit=0;
      if(scrolling|crop)
         scrollingpos=16;
      else
         scrollingpos=0;
      mode=3;
      if(pBoard->scaler)
      {
         for(i=0;i<256;i++)
            flipscaler[i]=scaler2[255-i];
      }
      else
      {
         for(i=0;i<256;i++)
            flipscaler[i]=scaler[255-i];
      }
   }
   else
   {
      scale=0;
      scrolling=0;
      crop=0;
   }

   if(arcade)
      finalmode=mode+2;
   else
      finalmode=mode+scanlines;


   tweakedmode=twkmodes[finalmode];
   tweakedmode[H_TOTAL_INDEX]=tweakvalues[finalmode].htotal;
   tweakedmode[V_TOTAL_INDEX]=tweakvalues[finalmode].vtotal;

   scr_x_size=sxsizes[finalmode];
   scr_y_size=sysizes[finalmode];
}

void settweakmode(void)
{

   setgmode(0x13);
   centermode(centerx+tweakvalues[finalmode].centx,centery+tweakvalues[finalmode].centy);
   dumpsettings();
   setarcademode();
}

void setgmode(int mode)
{
	__dpmi_regs r;
	if(mode<0x100)
		r.x.ax = mode;
	else
	{
		r.x.ax = 0x4f02;
		r.x.bx = mode;
	}
	__dpmi_int(0x10, &r);

}


void waitsync(void)
{
	__asm__ __volatile__
	(
		".align 4 \n"
//wait for retace
      "movw    $0x3da,%%dx \n"
"1:\n"
      "inb     %%dx,%%al \n"
      "testb      $8,%%al \n"
      "jz         1b \n"
//outputs (clobbered inputs)
      :
// inputs -
      :
// registers modified
      :  "dx",  "cc", "memory"

   );
}

void waitsync2(void)
{
	__asm__ __volatile__
	(
		".align 4 \n"
//wait for retace
      "movw    $0x3da,%%dx \n"
"1:\n"
      "inb     %%dx,%%al \n"
      "testb      $8,%%al \n"
      "jnz         1b \n"
"2:\n"
      "inb     %%dx,%%al \n"
      "testb      $8,%%al \n"
      "jz         2b \n"
//outputs (clobbered inputs)
      :
// inputs -
      :
// registers modified
      :  "dx",  "cc", "memory"

   );
}


void fastclear(void)
{
   int dummy1,dummy2,dummy3,dummy4;


	__asm__ __volatile__
	(
		".align 4 \n"
//save es and set our selector
      "pushw   %%es  \n"
		"movw		%%ax,%%es \n"
      "movl    $512,%%ebx \n"
      "subl    %%ecx,%%ebx \n"
      "cld \n"
      "shrl    $2,%%ecx \n"
      "xorl    %%eax,%%eax \n"
//height loop
"1:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "stosl \n"
//move onto next line
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     1b \n"

      "popw    %%es \n"

//outputs (clobbered inputs)
		: "=a" (dummy1),
        "=D" (dummy2),
        "=c" (dummy3),
        "=d" (dummy4)
// inputs -
      :"0" (DataSeg),
       "1" (pBoard->pScreen),
       "2" (pBoard->boardScreen[realorient].xsize),
       "3" (pBoard->boardScreen[realorient].ysize)
// registers modified
      :  "bx","cc", "memory"
	);
}

void fastclearcolor(int col)
{
   int dummy1,dummy2,dummy3,dummy4,dummy5;


	__asm__ __volatile__
	(
		".align 4 \n"
//save es and set our selector
      "pushw   %%es  \n"
		"movw		%%ax,%%es \n"

      "movb    %%bl,%%bh \n"
      "movw    %%bx,%%ax \n"
      "shll    $16,%%eax \n"
      "movw    %%bx,%%ax \n"


      "movl    $512,%%ebx \n"
      "subl    %%ecx,%%ebx \n"
      "cld \n"
      "shrl    $2,%%ecx \n"

//height loop
"1:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "stosl \n"
//move onto next line
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     1b \n"

      "popw    %%es \n"

//outputs (clobbered inputs)
		: "=a" (dummy1),
        "=D" (dummy2),
        "=c" (dummy3),
        "=d" (dummy4),
        "=b" (dummy5)
// inputs -
      :"0" (DataSeg),
       "1" (pBoard->pScreen),
       "2" (pBoard->boardScreen[realorient].xsize),
       "3" (pBoard->boardScreen[realorient].ysize),
       "4" (col)
// registers modified
      :  "cc", "memory"
	);
}

void put(pBYTE pData,int xsize,int ysize,long addr, short seg)
{
   int dummy1,dummy2,dummy3,dummy4,dummy5;
   static int pantrip;
   pData+=(scrollingpos<<9);
   if(pan)
   {
      pantrip++;
      if(pantrip==4)
      {
         scrollingpos+=pandir;

         if(scrollingpos==16&&pandir==-1)
            pan=0;
         if(scrollingpos==0)
            pandir=1;

         if(scrollingpos==32)
            pandir=-1;
         pantrip=0;
      }
   }

	__asm__ __volatile__
	(
		".align 4 \n"
//save es and set our selector
		"pushw		%%es	\n"
		"movw		%%ax,%%es \n"
      "movl    $512,%%eax \n"
      "subl    %%ecx,%%eax \n"
      "cld \n"
      "movl    _scr_x_size,%%ebx \n"
      "subl    %%ecx,%%ebx \n"
      "shrl    $2,%%ecx \n"
//height loop
"1:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     1b \n"

      "popw    %%es \n"


//outputs (clobbered inputs)
		: "=a" (dummy1),
        "=S" (dummy2),
        "=c" (dummy3),
        "=d" (dummy4),
        "=D" (dummy5)
// inputs -
		:"0" (seg),
       "1" (pData),
       "2" (xsize),
       "3" (ysize),
       "4" (addr)
// registers modified
      :  "bx","cc", "memory"
	);
}

void setupdirty(int ysize)
{
//4 dirty pages
   dsize=ysize>>2;
   ddestoffset=(scr_x_size*dsize);
   dsrcoffset=(dsize<<9);
   sdirt0=sdirt1=sdirt2=sdirt3=1;
   dpage[0]=&sdirt0;
   dpage[1]=&sdirt1;
   dpage[2]=&sdirt2;
   dpage[3]=&sdirt3;
   dpage[4]=&sdummy;
   dyoff=pBoard->boardScreen[realorient].yoff;
}

void putscale(pBYTE pData,int xsize,int ysize,long addr, short seg)
{
   int dummy1,dummy2,dummy3,dummy4,dummy5;
   if(flipxy)
      pscale=flipscaler;
   else
   {
      if(pBoard->scaler)
         pscale=scaler2;
      else
         pscale=scaler;
   }

	__asm__ __volatile__
	(
		".align 4 \n"
//save es and set our selector
      "pushw   %%es  \n"

      "pushl   %%edx \n"


		"movw		%%ax,%%es \n"

      "movl    _pscale,%%eax \n"
      "pushl   %%eax \n"

      "movl    $512,%%eax \n"
      "subl    %%ecx,%%eax \n"
      "cld \n"
      "movl    _scr_x_size,%%ebx \n"
      "subl    %%ecx,%%ebx \n"
      "shrl    $2,%%ecx \n"

      "movl    %%ecx,_scaletrip \n"
//height loop
"1:\n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get scale trip array back
      "popl    %%edx \n"
      "addl    (%%edx),%%esi \n"
      "addl    $4,%%edx \n"

//move scale trip array pointer out of the way
      "movl    %%edx,%%ecx \n"
//get height index back
      "popl    %%edx \n"
      "decl    %%edx \n"
      "jz      2f \n"
//save height index
      "pushl   %%edx \n"
//save scale trip pointer
      "pushl   %%ecx \n"
      "movl    _scaletrip,%%ecx \n"
      "jmp     1b \n"
"2:\n"
      "popw    %%es \n"


//outputs (clobbered inputs)
		: "=a" (dummy1),
        "=S" (dummy2),
        "=c" (dummy3),
        "=d" (dummy4),
        "=D" (dummy5)
// inputs -
		:"0" (seg),
       "1" (pData),
       "2" (xsize),
       "3" (ysize),
       "4" (addr)
// registers modified
      :  "bx","cc", "memory"
	);
}


void putdirty(pBYTE pData,int xsize,int ysize,long addr, short seg)
{
   int dummy1,dummy2,dummy3,dummy4,dummy5;
	__asm__ __volatile__
	(
		".align 4 \n"
//save es and set our selector
		"pushw		%%es	\n"
		"movw		%%ax,%%es \n"
      "movl    $512,%%eax \n"
      "subl    %%ecx,%%eax \n"
      "cld \n"
      "movl    _scr_x_size,%%ebx \n"
      "subl    %%ecx,%%ebx \n"
      "shrl    $2,%%ecx \n"

//save page size
      "pushl   %%edx \n"
//page 1 dirty ?
      "cmpl    $1,_sdirt0 \n"
      "jne     2f \n"
//height loop
"1:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     1b \n"
      "jmp     3f \n"
"2:\n"
//not blitted, move source + destination pointers
      "addl    _ddestoffset,%%edi \n"
      "addl    _dsrcoffset,%%esi \n"
"3:\n"
//get height back
      "popl    %%edx \n"
//save page size
      "pushl   %%edx \n"
//page 2 dirty ?
      "cmpl    $1,_sdirt1 \n"
      "jne     5f \n"
//height loop
"4:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     4b \n"
      "jmp     6f \n"
"5:\n"
//not blitted, move source + destination pointers
      "addl    _ddestoffset,%%edi \n"
      "addl    _dsrcoffset,%%esi \n"
"6:\n"
//get height back
      "popl    %%edx \n"

//save page size
      "pushl   %%edx \n"
//page 3 dirty (ho ho)?
      "cmpl    $1,_sdirt2 \n"
      "jne     8f \n"
//height loop
"7:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     7b \n"
      "jmp     9f \n"
"8:\n"
//not blitted, move source + destination pointers
      "addl    _ddestoffset,%%edi \n"
      "addl    _dsrcoffset,%%esi \n"
"9:\n"
//get height back
      "popl    %%edx \n"


//page 4 dirty ?
      "cmpl    $1,_sdirt3 \n"
      "jne     11f \n"
//height loop
"10:\n"
      "pushl   %%ecx \n"
//width loop
      "rep \n"
      "movsl \n"
//move onto next line
      "addl    %%eax,%%esi \n"
      "addl    %%ebx,%%edi \n"
//get width size back and loop
      "popl    %%ecx \n"
      "decl    %%edx \n"
      "jnz     10b \n"
"11:\n"

      "popw    %%es \n"


//outputs (clobbered inputs)
		: "=a" (dummy1),
        "=S" (dummy2),
        "=c" (dummy3),
        "=d" (dummy4),
        "=D" (dummy5)
// inputs -
		:"0" (seg),
       "1" (pData),
       "2" (xsize),
       "3" (dsize),
       "4" (addr)
// registers modified
      :  "bx","cc", "memory"
	);
   sdirt0=sdirt1=sdirt2=sdirt3=0;
}


void putvesa(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y;
   unsigned long *pLong;
   int srcmove;
   int destmove;
   _farsetsel(lb_segment);

   pLong=(unsigned long *)pData;
   destmove=modeinfo.BytesPerScanLine-xsize;

   xsize=xsize>>2;
   srcmove=128-xsize;


   for(y=0;y<ysize;y++)
   {
      for(x=0;x<xsize;x++,pLong++,addr+=4)
         _farnspokel(addr,*pLong);
      pLong+=srcmove;
      addr+=destmove;
   }
}

void clearvesamem(int col)
{
   int x,y,xsize;
   unsigned long out;
   long addr=0;

   if(!UsingVESA)
      return;

   out=col|(col<<8)|(col<<16)|(col<<24);
   xsize=VESAx>>2;
   _farsetsel(lb_segment);


   for(y=0;y<VESAy;y++)
   {
      for(x=0;x<xsize;x++,addr+=4)
         _farnspokel(addr,out);

   }

}

void putvesadbl(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y;
   unsigned long out;
   long addr2;
   int srcmove;
   int destmove;
   _farsetsel(lb_segment);

   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;
   addr2=addr+modeinfo.BytesPerScanLine;


   srcmove=512-xsize;

   xsize=xsize>>1;

   for(y=0;y<ysize;y++)
   {
      for(x=0;x<xsize;x++,pData+=2,addr+=4,addr2+=4)
      {
         out=*pData|(*pData<<8)|(pData[1]<<16)|(pData[1]<<24);
         _farnspokel(addr,out);
         _farnspokel(addr2,out);
      }
      pData+=srcmove;
      addr+=destmove;
      addr2+=destmove;
   }
}

void putvesascan(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y;
   unsigned long out;
   int srcmove;
   int destmove;
   _farsetsel(lb_segment);


   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;


   srcmove=512-xsize;

   xsize=xsize>>1;

   for(y=0;y<ysize;y++)
   {
      for(x=0;x<xsize;x++,pData+=2,addr+=4)
      {
         out=*pData|(*pData<<8)|(pData[1]<<16)|(pData[1]<<24);
         _farnspokel(addr,out);
      }
      pData+=srcmove;
      addr+=destmove;
   }
}

void putvesavertscan(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y;
   unsigned long out;
   long addr2;
   int srcmove;
   int destmove;
   _farsetsel(lb_segment);


   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;
   addr2=addr+modeinfo.BytesPerScanLine;


   srcmove=512-xsize;

   xsize=xsize>>1;

   for(y=0;y<ysize;y++)
   {
      for(x=0;x<xsize;x++,pData+=2,addr+=4,addr2+=4)
      {
         out=*pData|(pData[1]<<16);
         _farnspokel(addr,out);
         _farnspokel(addr2,out);
      }
      pData+=srcmove;
      addr+=destmove;
      addr2+=destmove;
   }
}

void putvesadirty(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y,page;
   unsigned long *pLong;
   int srcmove;
   int srcmove2;
   int destmove;
   int destmove2;
   _farsetsel(lb_segment);

   pLong=(unsigned long *)pData;
   destmove=modeinfo.BytesPerScanLine-xsize;
   destmove2=modeinfo.BytesPerScanLine*dsize;

   xsize=xsize>>2;
   srcmove=128-xsize;
   srcmove2=(dsize<<7);

   for(page=0;page<4;page++)
   {
      if(*dpage[page])
      {
//blit
         for(y=0;y<dsize;y++)
         {

            for(x=0;x<xsize;x++,pLong++,addr+=4)
               _farnspokel(addr,*pLong);
            pLong+=srcmove;
            addr+=destmove;
         }
      }
      else
      {
//no blit
         pLong+=srcmove2;
         addr+=destmove2;
      }
   }
   sdirt0=sdirt1=sdirt2=sdirt3=0;
}

void putvesadirtydbl(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y,page;
   unsigned long out;
   long addr2;
   int srcmove;
   int srcmove2;
   int destmove;
   int destmove2;
   _farsetsel(lb_segment);

   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;
   destmove2=(modeinfo.BytesPerScanLine*dsize)<<1;


   addr2=addr+modeinfo.BytesPerScanLine;

   srcmove=512-xsize;
   srcmove2=(dsize<<9);

   xsize=xsize>>1;
   for(page=0;page<4;page++)
   {
      if(*dpage[page])
      {
//blit
         for(y=0;y<dsize;y++)
         {

            for(x=0;x<xsize;x++,pData+=2,addr+=4,addr2+=4)
            {
               out=*pData|(*pData<<8)|(pData[1]<<16)|(pData[1]<<24);
               _farnspokel(addr,out);
               _farnspokel(addr2,out);
            }
            pData+=srcmove;
            addr+=destmove;
            addr2+=destmove;
         }
      }
      else
      {
//no blit
         pData+=srcmove2;
         addr+=destmove2;
         addr2+=destmove2;
      }
   }
   sdirt0=sdirt1=sdirt2=sdirt3=0;
}

void putvesadirtyvertscan(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y,page;
   unsigned long out;
   long addr2;
   int srcmove;
   int srcmove2;
   int destmove;
   int destmove2;
   _farsetsel(lb_segment);

   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;
   destmove2=(modeinfo.BytesPerScanLine*dsize)<<1;


   addr2=addr+modeinfo.BytesPerScanLine;

   srcmove=512-xsize;
   srcmove2=(dsize<<9);

   xsize=xsize>>1;
   for(page=0;page<4;page++)
   {
      if(*dpage[page])
      {
//blit
         for(y=0;y<dsize;y++)
         {

            for(x=0;x<xsize;x++,pData+=2,addr+=4,addr2+=4)
            {
               out=*pData|(pData[1]<<16);
               _farnspokel(addr,out);
               _farnspokel(addr2,out);
            }
            pData+=srcmove;
            addr+=destmove;
            addr2+=destmove;
         }
      }
      else
      {
//no blit
         pData+=srcmove2;
         addr+=destmove2;
         addr2+=destmove2;
      }
   }
   sdirt0=sdirt1=sdirt2=sdirt3=0;
}

void putvesadirtyscan(pBYTE pData,int xsize,int ysize,long addr)
{
   int x,y,page;
   unsigned long out;
   int srcmove;
   int srcmove2;
   int destmove;
   int destmove2;
   _farsetsel(lb_segment);

   destmove=(modeinfo.BytesPerScanLine-xsize)<<1;
   destmove2=(modeinfo.BytesPerScanLine*dsize)<<1;



   srcmove=512-xsize;
   srcmove2=(dsize<<9);

   xsize=xsize>>1;
   for(page=0;page<4;page++)
   {
      if(*dpage[page])
      {
//blit
         for(y=0;y<dsize;y++)
         {

            for(x=0;x<xsize;x++,pData+=2,addr+=4)
            {
               out=*pData|(*pData<<8)|(pData[1]<<16)|(pData[1]<<24);
               _farnspokel(addr,out);
            }
            pData+=srcmove;
            addr+=destmove;
         }
      }
      else
      {
//no blit
         pData+=srcmove2;
         addr+=destmove2;
      }
   }
   sdirt0=sdirt1=sdirt2=sdirt3=0;
}




void centermode(int centx,int centy)
{
   int hrt,vrt_start,temp,vert_total,vert_display,center,hrt_start;
	int vblnk_start,vrt,vblnk,hrtval;
	int hblnk;

//vertical retrace width
   vrt=8;
//check the clock speed, to work out the retrace width
   if(tweakedmode[CLOCK_INDEX]==0xe7)
	{
      if(arcade)
		{
         hblnk=3;
         hrt=11;
		}
		else
		{
         hblnk=3;
         hrt=6;
		}
	}
	else
	{
      if(arcade)
		{
         hblnk=3;
         hrt=10;
		}
		else
		{
         hblnk=3;
         hrt=5;
		}
	}
//our center 'tweak' variable
   center=centx;
//check for double scanline rather than half clock
   if(tweakedmode[H_TOTAL_INDEX]>0x96)
	{
		hrt<<=1;
		hblnk<<=1;
		center<<=1;
	}
//set the hz retrace
   hrt_start=tweakedmode[H_RETRACE_START_INDEX];
   hrt_start+=center;
//make sure it's legal
   if(hrt_start<=tweakedmode[H_DISPLAY_INDEX])
      hrt_start=tweakedmode[H_DISPLAY_INDEX]+1;

   tweakedmode[H_RETRACE_START_INDEX]=hrt_start;
   temp=hrt_start+hrt;
   hrtval=temp&0x1f;

// set the hz blanking
   temp=tweakedmode[H_BLANKING_START_INDEX];
   temp+=hblnk;

   tweakedmode[H_BLANKING_END_INDEX]=(temp & 0x1f)|0x80;
//include the 5th bit of the horizontal blanking in the horizontal retrace reg.
   hrtval|=((temp&0x20)<<2);
   tweakedmode[H_RETRACE_END_INDEX]=hrtval;


//get the vt retrace
   vrt_start=tweakedmode[V_RETRACE_START_INDEX]|((tweakedmode[OVERFLOW_INDEX]&0x04)<<6)|
            ((tweakedmode[OVERFLOW_INDEX]&0x80)<<2);

//set the new retrace start
   vrt_start+=centy;
//check it's legal, get the display line count
   vert_display=(tweakedmode[V_END_INDEX]|((tweakedmode[OVERFLOW_INDEX]&0x02)<<7)|
                  ((tweakedmode[OVERFLOW_INDEX]&0x40)<<3)) + 1;

   if(vrt_start<vert_display)
      vrt_start=vert_display;

//and get the vertical line count
   vert_total=tweakedmode[V_TOTAL_INDEX]|((tweakedmode[OVERFLOW_INDEX]&0x01)<<8)|
               ((tweakedmode[OVERFLOW_INDEX]&0x20)<<4);



   tweakedmode[V_RETRACE_START_INDEX]=(vrt_start&0xff);
   tweakedmode[OVERFLOW_INDEX]&=~0x84;
   tweakedmode[OVERFLOW_INDEX]|=((vrt_start&0x100)>>6);
   tweakedmode[OVERFLOW_INDEX]|=((vrt_start&0x200)>>2);
   temp=vrt_start+vrt;


   if(temp>vert_total)
      temp=vert_total;


   tweakedmode[V_RETRACE_END_INDEX]&=~0x0f;
   tweakedmode[V_RETRACE_END_INDEX]|=(temp&0x0f);

//get the start of vt blanking
   vblnk_start=tweakedmode[V_BLANKING_START_INDEX]|((tweakedmode[OVERFLOW_INDEX]&0x08)<<5)|
               ((tweakedmode[MAXIMUM_SCANLINE_INDEX]&0x20)<<4);

//and the end
   temp=vblnk_start&~0xff;
   temp|=tweakedmode[V_BLANKING_END_INDEX];

//get the width
   vblnk=temp-vblnk_start;
//get the new value
   vblnk_start+=centy;
//check it's legal
   if(vblnk_start<vert_display)
      vblnk_start=vert_display;
   if(vblnk_start>vert_total)
      vblnk_start=vert_total;

//set vblank start
   tweakedmode[V_BLANKING_START_INDEX]=(vblnk_start&0xff);
   tweakedmode[OVERFLOW_INDEX]&=~0x08;
   tweakedmode[OVERFLOW_INDEX]|=((vblnk_start & 0x100)>>5);
   tweakedmode[MAXIMUM_SCANLINE_INDEX]&=~0x20;
   tweakedmode[MAXIMUM_SCANLINE_INDEX]|=((vblnk_start&0x200)>>4);
//set the vblank end
   temp=vblnk_start+vblnk;
//check it's legal
   if(temp>vert_total)
      temp=vert_total;
   tweakedmode[V_BLANKING_END_INDEX]=(temp&0xff);
}

int movescreen(int xmove,int ymove)
{
   BYTE hrt_start,hrt_end;
   int ovrflow,ovrflow_out;
   int vrt_start,vrt_end,temp,vtot,htot,hsize,hdisp;
//clear CRTC protection
   clearVGAregs();
//get current H and V totals
   getCRTChv(&htot,&vtot,&ovrflow,&hsize);
//horizontal
   if(xmove)
	{
      hrt_start=readCRTC(0x04);
      hrt_start+=xmove;
      hrt_end=hrt_start+hsize;
      hdisp=readCRTC(0x01);
//check if the new value is legal
      if(hrt_start<hdisp||hrt_end>htot+3)
			return 0;

      writeCRTC(0x04,hrt_start);

      temp=readCRTC(0x05);
      temp&=~0x1f;
      hrt_end&=0x1f;
      hrt_end|=temp;

      writeCRTC(0x05,hrt_end);
		return xmove;
	}
	else
	{
//vertcal
		ovrflow_out = ovrflow;
//get the vt retrace
      vrt_start=readCRTC(0x10)|((ovrflow&0x04)<<6)|((ovrflow&0x80)<<2);
      vrt_start+=ymove;
      vrt_end=vrt_start+2;
//check if the new value is legal
      if(vrt_start<getVtEndDisplay()||vrt_end>=(vtot-9))
         return 0;

      vrt_end=(vrt_end&0x0f)|(readCRTC(0x11)&~0x0f);
      writeCRTC(0x10,vrt_start);
      writeCRTC(0x11,vrt_end);
//update the overflow register
      ovrflow_out&=~0x84;
      ovrflow_out|=(((vrt_start&0x100)>>6)|(vrt_start&0x200)>>2);
      writeCRTC(0x07,ovrflow_out);
		return ymove;
	}
}

//read a CRTC register at a given index
int readCRTC(int nIndex)
{
   outportb(0x3d4,nIndex);
   return inportb(0x3d5);
}

//write a CRTC register at a given index
void writeCRTC(int nIndex, int nValue)
{
	int outval;
   outval=nIndex|((nValue&0xff)<<8);
   outportw(0x3d4,outval);
}


void clearVGAregs(void)
{
   BYTE in;
   outportb(0x3d4,0x11);
   in=inportb(0x3d5)&0x7f;
   outportb(0x3d4,0x11);
   outportb(0x3d5,in);
}

//get h/v totals, overflow and horzizontal retrace size
void getCRTChv(int *htot, int *vtot, int *ovrflow,int *hsize)
{
//overflow
   *ovrflow=readCRTC(0x07);
//horizontal
   *htot=readCRTC(0x00);
//vertical
   *vtot=readCRTC(0x06)|((*ovrflow&0x01)<<8)|((*ovrflow&0x20)<<4);
//check for double width scanline
   if(*htot>0x96)
      *hsize=20;
	else
      *hsize=10;
}

//Get vertical display height
//-it's stored over 3 registers
int getVtEndDisplay(void)
{
   int nVert;
//get first 8 bits
   nVert=readCRTC(VT_DISPLAY_END);
//get 9th bit
   nVert|=(readCRTC(CRTC_OVERFLOW)&0x02)<<7;
//and the 10th
   nVert|=(readCRTC (CRTC_OVERFLOW)&0x40)<<3;
	return nVert;
}

//calculate (the approximate) horizontal and vertical refresh rates
void calcvideorates(float *hrate,float *vrate)
{
	float dot_clock,rep_dot_clock, htime;
	int htot,vtot,dummy;
//check which dot clock speed we're using
   if(tweakedmode[CLOCK_INDEX]==0xe3)
      dot_clock=25000.0F;
   else
      dot_clock=28000.0F;
//check for dot clock halfing
   if(tweakedmode[CLOCKING_MODE_INDEX]&0x08)
      dot_clock=dot_clock/2.0F;

   rep_dot_clock=1.0F/dot_clock;

//get the h/v totals
   getCRTChv(&htot,&vtot,&dummy,&dummy);
//assume nobody's using CGA cards anymore, and apply VGA/SVGA offset to horizontal total
   htot+=5;
//calc the time for one scanline
   htime=rep_dot_clock*(htot*8.0F);
//calc h&v refresh rates
   *hrate=1.0F/htime;
   *vrate=(1.0F/(htime*(float)vtot))*1000.0f;
//halve the vertical refresh rate for scanline modes
   if(scanlines&&!arcade)
      *vrate=*vrate/2.0F;
}

void writetweakvals(void)
{
   int idx;
   FILE *fOut;

   fOut=fopen("vantage.twk","wt");


   fprintf(fOut,"\n#Display mode tweak values\n#It is advisable to use VAntAGE's UI to alter these values\n"\
               "#rather than editing them directly in this file\n");
   idx=0;
   while(*tweakvalues[idx].basename)
   {
      fprintf(fOut,"\n#Mode %s\n",tweakvalues[idx].basename);

      fprintf(fOut,"%s_centx=%d\n",tweakvalues[idx].basename,tweakvalues[idx].centx);
      fprintf(fOut,"%s_centy=%d\n",tweakvalues[idx].basename,tweakvalues[idx].centy);
      fprintf(fOut,"%s_htot=%d\n",tweakvalues[idx].basename,tweakvalues[idx].htotal);
      fprintf(fOut,"%s_vtot=%d\n",tweakvalues[idx].basename,tweakvalues[idx].vtotal);

      idx++;
   }
   fclose(fOut);
}

void readtweakvals(void)
{
   int idx;
   FILE *fin;
   char buffer[256];

   fin=fopen("vantage.twk","rt");

   if(fin)
   {
      while(fgets(buffer,255,fin))
      {
         if(buffer[0]!='#')
         {
            buffer[strlen(buffer)-1]=0;
            strlwr(buffer);
            idx=0;
            while(*tweakvalues[idx].basename)
            {
               if(gettweak(buffer,tweakvalues[idx].basename,"centx",&tweakvalues[idx].centx))
                  break;
               if(gettweak(buffer,tweakvalues[idx].basename,"centy",&tweakvalues[idx].centy))
                  break;
               if(gettweak(buffer,tweakvalues[idx].basename,"htot",&tweakvalues[idx].htotal))
                  break;
               if(gettweak(buffer,tweakvalues[idx].basename,"vtot",&tweakvalues[idx].vtotal))
                  break;
               idx++;
            }
         }
      }
      fclose(fin);
   }

}

int gettweak(char *intext,char *base,char *suffix,int *pval)
{
   char workbuf[256];
   char buffer[128];

   sprintf(buffer,"%s_%s",base,suffix);
   if(strstr(intext,buffer))
   {
      if(getitem(workbuf,intext,1,255,'='))
      {
         *pval=atoi(workbuf);
         return TRUE;
      }
   }
   return FALSE;
}

void getcurtweakvals(int *htotal,int *vtotal,int *centx,int *centy)
{
   *htotal=tweakvalues[finalmode].htotal;
   *vtotal=tweakvalues[finalmode].vtotal;
   *centx=tweakvalues[finalmode].centx;
   *centy=tweakvalues[finalmode].centy;
}

void setcurtweakvals(int htotal,int vtotal,int centx,int centy)
{
   tweakvalues[finalmode].htotal=htotal;
   tweakvalues[finalmode].vtotal=vtotal;
   tweakvalues[finalmode].centx=centx;
   tweakvalues[finalmode].centy=centy;
}

int adjusttweaktotals(int hmove, int vmove)
{
   int curh,curv,ovrflow,hrt_end,hsize,vrt_end,vrt_start;
   int newh,newv,byth,bytv;

//clear CRTC protection
   clearVGAregs();
//get existing totals
   getCRTChv(&curh,&curv,&ovrflow,&hsize);
   hrt_end=readCRTC(0x04)+ hsize;
   vrt_start=readCRTC(0x10)|((ovrflow&0x04)<<6)|((ovrflow & 0x80)<<2);
   vrt_end=vrt_start+10;

//get the new totals
   newh=curh+hmove;
   newv=curv+vmove;
//get least significant 8bits of both totals
   byth=(newh&0xff);
   bytv=(newv&0xff);

//check they're legal
   if(hmove)
   {
      if(newh>=hrt_end&&(byth-hmove)==(curh&0xff))
      {
         writeCRTC(0x00,byth);
         return hmove;
      }
   }

   if(vmove)
   {
      if(newv>=vrt_end&&(bytv-vmove)==(curv&0xff))
      {
         writeCRTC(0x06, bytv);
         return vmove;
      }
   }
   return 0;
}

void pandisplay(void)
{
   if(pan)
      return;
   pan=1;
   pandir=-1;
}

void dumpsettings(void)
{
   int i,j;
   char workbuf[64];
   char buffer[512];
   if(!logging)
      return;

   loginfo("Generated tweak values :");
   for(i=0;i<5;i++)
   {
      *buffer=0;
      for(j=0;j<5;j++)
      {
         sprintf(workbuf,"0x%x,",tweakedmode[(i*5)+j]);
         strcat(buffer,workbuf);
      }
      loginfo(buffer);
   }
}

void setstdpal(void)
{
	int	n;
   pBYTE table;
   table=intpal;
	for(n=0;n<256;n++)
	{
		outportb(0x3c8,n);
		outportb(0x3c9,(*table++)&63);
		outportb(0x3c9,(*table++)&63);
		outportb(0x3c9,(*table++)&63);
	}
}
