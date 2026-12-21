#include "main.h"
#include "globals.h"

static unsigned long realseg;
static int realsel;
static char OEMString[256];
static int MapCreate=FALSE;
static int VESAInit=FALSE;

static VESAINFO vesainfo;
MODEINFO modeinfo;
static PMINFO *pminfo = NULL;           /* VESA 2.0 pmode interface */

static __dpmi_regs r;
static int vidmem;

unsigned long lb_linear = 0;       /* linear address of framebuffer */
int lb_segment = 0;                /* descriptor for the buffer */


int getvesainfo(void)
{
   int i;

   unsigned long addr;

//allocate some space in real mode memory
   realseg=__dpmi_allocate_dos_memory(1024,&realsel);

   VESAInit=TRUE;

//copy blank VESA structure to it
   memset(&vesainfo,0,sizeof(VESAINFO));
   memcpy(vesainfo.VESASignature,"VBE2",4);

   dosmemput(&vesainfo,sizeof(VESAINFO),PM_MASK(realseg));

   r.x.ax=0x4F00;
   r.x.di=0;
   r.x.es=realseg;
   __dpmi_int(0x10,&r);
   if (r.h.ah)
   {
      loginfo("No VESA 2 bios found");
      return FALSE;
   }
//get the info
   dosmemget(PM_MASK(realseg),sizeof(VESAINFO),&vesainfo);
   if(strncmp(vesainfo.VESASignature, "VESA", 4) != 0)
   {
      loginfo("VESA signature not found");
      return FALSE;
   }

   if (vesainfo.VESAVersion < 0x200)
   {
      loginfo("VESA Version is less than 2.0, not supported");
      return FALSE;
   }

   addr=RM_MASK(vesainfo.OEMStringPtr);
   _farsetsel(DosDataSeg);
   i=0;

   do
   {
      OEMString[i]=_farnspeekb(addr++);
   } while (OEMString[i++]);

   vidmem=vesainfo.TotalMemory<<16;


   return TRUE;

}

//find a linear 8bit VESA mode w x h
int findvesamode(int w,int h,int *pmode)
{

   unsigned short mode[MAX_VESA_MODES];
   int memorymodel, bitsperpixel;
   int redmasksize, greenmasksize, bluemasksize;
   int greenmaskpos;
   int reservedmasksize, reservedmaskpos;
   int rs, gs, bs, gp, rss, rsp;
   int c, modes;
   long mode_ptr;


   mode_ptr = RM_MASK(vesainfo.VideoModePtr);
   modes = 0;

   _farsetsel(DosDataSeg);

   while ((mode[modes] = _farnspeekw(mode_ptr)) != 0xFFFF)
   {
      modes++;
      mode_ptr += 2;
   }
//8bit
   memorymodel = 4;
   bitsperpixel = 8;
   redmasksize = greenmasksize = bluemasksize = 0;
   greenmaskpos = 0;
   reservedmasksize = 0;
   reservedmaskpos = 0;
   *pmode=-1;


   /* search the list of modes */
   for (c=0; c<modes; c++)
   {
      if (getmodeinfo(mode[c]))
      {
         rs=modeinfo.RedMaskSize;
         gs=modeinfo.GreenMaskSize;
         bs=modeinfo.BlueMaskSize;
         gp=modeinfo.GreenMaskPos;
         rss=modeinfo.ReservedMaskSize;
         rsp=modeinfo.ReservedMaskPos;
         if (((modeinfo.ModeAttributes & 25) == 25) &&
               (modeinfo.ModeAttributes&0x80)&&
               (modeinfo.XResolution == w) &&
               (modeinfo.YResolution == h) &&
               (modeinfo.NumberOfPlanes == 1) &&
               MEM_MATCH(modeinfo.MemoryModel, memorymodel) &&
               BPP_MATCH(modeinfo.BitsPerPixel, bitsperpixel) &&
               (rs == redmasksize) && (gs == greenmasksize) &&
               (bs == bluemasksize) && (gp == greenmaskpos) &&
               RES_SIZE_MATCH(rss, reservedmasksize, modeinfo.BitsPerPixel) &&
               RES_POS_MATCH(rsp, reservedmaskpos, modeinfo.BitsPerPixel))
         {

            *pmode=mode[c];
            return TRUE;
         }
      }
   }

   return FALSE;
}


int getmodeinfo(int mode)
{

   memset(&modeinfo,0,sizeof(MODEINFO));
   dosmemput(&modeinfo,sizeof(MODEINFO),PM_MASK(realseg));

   r.x.ax=0x4f01;
   r.x.di=0;
   r.x.es=realseg;
   r.x.cx=mode;
   __dpmi_int(0x10,&r);
   if (r.h.ah)
      return FALSE;

   dosmemget(PM_MASK(realseg),sizeof(MODEINFO),&modeinfo);

   return TRUE;

}

int setvesamode(int vmode)
{
   if(strstr(OEMString,"Trio64"))
   {
      r.x.ax = 0x13;
      __dpmi_int(0x10,&r);
   }

   r.x.ax=0x4F02;
   r.x.bx=vmode|0x4000;
   __dpmi_int(0x10,&r);

   if(r.h.ah)
   {
      loginfo("Set (linear) VESA mode (0x%x) failed",vmode);
      printf("Failed to set (linear) VESA Mode (0x%x) \n",vmode);
      return FALSE;
   }


   if(!createphysicalmapping(&lb_linear,&lb_segment,modeinfo.PhysBasePtr,vidmem))
   {
      loginfo("Unable to create physical mapping");
      printf("Unable to create physical mapping\n");
   }
   loginfo("Set (linear) VESA mode (0x%x) OK",vmode);
   MapCreate=TRUE;

   return TRUE;
}

void clearvesa(void)
{
   if(!VESAInit)
      return;
   if(MapCreate)
   {
      MapCreate=FALSE;
      removelinearmapping(&lb_linear);
      removeselector(&lb_segment);
   }

   __dpmi_free_dos_memory(realsel);
}

int createphysicalmapping(unsigned long *linear, int *segment, unsigned long physaddr, int size)
{
   if(!createlinearmapping(linear,physaddr,size))
      return FALSE;

   if(!createselector(segment,*linear,size))
   {
      removelinearmapping(linear);
      return FALSE;
   }

   return TRUE;
}

int createlinearmapping(unsigned long *linear, unsigned long physaddr, int size)
{
   __dpmi_meminfo meminfo;

   if (physaddr >= 0x100000)
   {
      /* map into linear memory */
      meminfo.address = physaddr;
      meminfo.size = size;
      if (__dpmi_physical_address_mapping(&meminfo)!=0)
         return FALSE;

      *linear = meminfo.address;

      /* lock the linear memory range */
      __dpmi_lock_linear_region(&meminfo);
   }
   else
      /* exploit 1 -> 1 physical to linear mapping in low megabyte */
      *linear = physaddr;

   return TRUE;
}



/* _remove_linear_mapping:
 *  Frees the DPMI resources being used to map a linear address range.
 */
void removelinearmapping(unsigned long *linear)
{
   __dpmi_meminfo meminfo;

   if (*linear)
   {
      if (*linear >= 0x100000)
      {
         meminfo.address = *linear;
         __dpmi_free_physical_address_mapping(&meminfo);
      }

      *linear = 0;
   }
}

int createselector(int *segment, unsigned long linear, int size)
{
   /* allocate an ldt descriptor */
   *segment = __dpmi_allocate_ldt_descriptors(1);
   if (*segment < 0)
   {
      *segment = 0;
      return FALSE;
   }

   /* set the descriptor base and limit */
   __dpmi_set_segment_base_address(*segment, linear);
   __dpmi_set_segment_limit(*segment, MAX(size-1, 0xFFFF));

   return TRUE;
}

void removeselector(int *segment)
{
   if (*segment)
   {
      __dpmi_free_ldt_descriptor(*segment);
      *segment = 0;
   }
}

int getvesamode(int *xsize,int *ysize,int *mode)
{

   if(realorient)
   {
      *xsize=320;
      *ysize=240;
   }
   else
   {
      *xsize=400;
      *ysize=300;
   }
//check for scanlines
   if(scanlines)
   {
      *xsize=*xsize<<1;
      *ysize=*ysize<<1;
   }
//try the mode
   loginfo("Trying linear VESA mode %dx%d",*xsize,*ysize);
   if(findvesamode(*xsize,*ysize,mode))
   {
      loginfo("Using VESA mode %dx%d",*xsize,*ysize);
      return TRUE;
   }
//try doubled mode
   if(!scanlines)
   {
      loginfo("No VESA mode %dx%d",*xsize,*ysize);

      *xsize=*xsize<<1;
      *ysize=*ysize<<1;
      loginfo("Trying linear VESA mode %dx%d",*xsize,*ysize);
      if(findvesamode(*xsize,*ysize,mode))
      {
         loginfo("Using VESA mode %dx%d",*xsize,*ysize);
         VESADouble=TRUE;
         return TRUE;
      }
   }
   loginfo("No suitable VESA mode found - using tweaked VGA modes");
   return FALSE;
}


