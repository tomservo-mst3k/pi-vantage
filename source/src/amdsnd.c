#include "main.h"
#include "amdsnd.h"

void amdiarsound(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb)
{
   switch(value)
   {
      case 1:
         playsample(2,17,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 9:
         playsample(2,18,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 4:
         playsample(0,4,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 12:
         playsample(2,7,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 5:
         playsample(5,14,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 6:
         playsample(2,5,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 10:
         playsample(4,16,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 11:
         playsample(3,11,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 3:
         playsample(6,15,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 14:
      case 15:
         playsample(4,15,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 16:
         playsample(1,0,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 19:
         playsample(0,1,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 22:
         playsample(0,6,2,DEFAULT_FREQ);
         break;
      case 25:
         playsample(0,13,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 28:
         playsample(0,10,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 31:
         playsample(0,9,ONE_SHOT,DEFAULT_FREQ);
         break;
      case 34:
         playsample(0,8,LOOP,DEFAULT_FREQ);
         break;
      case 37:
         playsample(0,2,LOOP,DEFAULT_FREQ);
         break;
      case 40:
         playsample(0,12,LOOP,DEFAULT_FREQ);
         break;
      case 43:
         playsample(0,3,LOOP,DEFAULT_FREQ);
         break;
   }
}

