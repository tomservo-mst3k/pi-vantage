#define HI_INTERVAL  4
#define MOD_DEPTH    0.1
#define SWEEP_DEPTH  0.24
#define MAX_AMOD     45
#define MAX_BMOD     33

//sinewave sample data
#define PHX_SINEWAVE \
   static BYTE sinewave[32] = \
   { \
      0x0f,0x0f,0x0f,0x06,0x06,0x09,0x09,0x06,0x06,0x09,0x06,0x0d,0x0f,0x0f,0x0d,0x00, \
      0xe6,0xde,0xe1,0xe6,0xeC,0xe6,0xe7,0xe7,0xe7,0xec,0xec,0xec,0xe7,0xe1,0xe1,0xe7, \
   };

//fixed point sine lookup table
#define PHX_SINE_LOOKUP \
   static fixed sintable[45]= \
   { \
      0,571,1131,1670,2175,2638,3050,3401,3686,3899,4036,4094,4071,3969,3789,3535,3212, \
      2826,2385,1897,1372,820,252,-320,-887,-1436,-1957,-2440,-2875,-3254,-3569,-3815, \
      -3985,-4078,-4091,-4024,-3878,-3656,-3362,-3003,-2585,-2117,-1607,-1065,-503 \
   };

void phoenixsndbw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void phoenixsndaw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void phoenixupdatesound(void);
void phoenixsetupsound(void);
void phoenixstartsound(void);
