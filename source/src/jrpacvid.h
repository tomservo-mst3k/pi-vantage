#ifndef _JRPAC_VID_H_
#define _JRPAC_VID_H_

void initjrpac(void);
void jrpacsetpal(pBYTE pIn);
void jrpacupdatescreen(void);
void jrpaccharbank(UINT32 offset,UINT8 value,struct MemoryWriteByte *mwb);
void jrppacsrpitebank(UINT32 offset,UINT8 value,struct MemoryWriteByte *mwb);
void jrpacprior(UINT32 offset,UINT8 value,struct MemoryWriteByte *mwb);
void clearjrpac(void);
void flipjrscreen(void);
void markjrdirty(void);

#endif
