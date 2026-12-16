#ifndef _SCRAM_VID_H_
#define _SCRAM_VID_H_

UINT8 watchdog_reset_r(UINT32 offset,struct MemoryReadByte * mrb);
UINT8 vidmirror(UINT32 offset,struct MemoryReadByte * mrb);
void scramint(void);
UINT8 scramprotread(UINT32 offset, struct MemoryReadByte *mrb);
UINT16 triplep_pip(UINT16 offset, struct z80PortRead *zpr);
UINT16 triplep_pap(UINT16 offset, struct z80PortRead *zpr);
void scramback(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
void scramupdatescreen(void);
void drawscrambullets(int buloffset);
void drawexilebullets(int buloffset);
void exileupdatescreen(void);
void initscram(void);
void scrampalupd(void);
void triplepmir(UINT32 offset, UINT8 value, struct MemoryWriteByte * mwb);
UINT8 devilnon(UINT32 offset,struct MemoryReadByte * mrb);
void initdevilfish(void);
void devilint(void);

#endif
