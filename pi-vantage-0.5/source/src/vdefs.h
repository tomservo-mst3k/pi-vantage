#ifndef _VDEF_H_
#define _VDEF_H_
//defs
#define TRUE   1
#define FALSE  0

//typedefs
typedef BYTE * pBYTE;
typedef WORD * pWORD;

typedef struct romstructTAG
{
   char filename[16];
   int start;
   int size;
   int offset;
} ROMSTRUCT;

typedef ROMSTRUCT * pROMSTRUCT;
#endif
