#include "main.h"
#include "globals.h"
#include "galsnd.h"
#include "mcrstsnd.h"




void moondeath(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   static int lastval;
   value&=1;
   if(value&&lastval!=value)
      playsample(0,1,ONE_SHOT,DEFAULT_FREQ);
   lastval=value;
}

void moonshoot(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   if(value&1)
      playsample(0,0,ONE_SHOT,DEFAULT_FREQ);
}



