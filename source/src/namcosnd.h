#ifndef _NAMCO_SND_H_
#define _NAMCO_SND_H_

#define NAMFREQ_SHIFT (namcochannel[idx].freq<<4)
#define NAMCO_SIZE   32

typedef struct namcochannelTAG
{
   int freq;
   int vol;
   pBYTE wave;
} NAMCOCHANNEL;


void namcostartsound(void);
void namcoupdatesound(void);
void namcosndw(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);

#endif
