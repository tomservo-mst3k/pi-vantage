#define DK_SOUND(x,y) \
   static int lastval; \
   if(value&&value!=lastval) \
      playsample(x,y,ONE_SHOT,DEFAULT_FREQ); \
   lastval=value;

#define DK_STOP_SOUND(x,y,z) \
   static int lastval; \
   if(lastval!=value&&value) \
   { \
      stopsample(z); \
      playsample(x,y,ONE_SHOT,DEFAULT_FREQ); \
   } \
   lastval=value;

void dkupdatesound(void);
void dkjrupdatesound(void);
void dksoundw1(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dktunew(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundclimbw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundjumpw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundlandw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundroarw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundsnapjaww(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsounddeathw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsounddropw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkfallw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkdeadw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkcoinw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkprizew(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrtunew(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundcoinw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void dkjrsoundhitw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
