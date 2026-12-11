/*
 * cz80.c - portable C Z80 core with the MZ80 3.x API, for VAntAGE/Pi.
 *
 * Written for the VAntAGE Raspberry Pi port as a drop-in replacement for
 * Neil Bradley's x86-assembly MZ80 (mz80.asm), which cannot run on ARM.
 * It reproduces the MZ80 behaviour the VAntAGE drivers depend on:
 *   - globals z80pc / z80Base / z80intAddr / z80nmiAddr for the active CPU
 *   - memory/IO handler lists (MemoryReadByte etc.), NULL handler = direct
 *     access through pUserArea, otherwise default access to z80Base[]
 *   - opcode/operand fetches straight from z80Base (bank switch = swap base)
 *   - z80pc is up to date (past the operand bytes) when a handler runs
 *   - mz80int(): IM0/IM1 jump to z80intAddr, IM2 vector from I:data;
 *     a refused interrupt stays pending until EI (+1 instruction) or the
 *     next mz80exec(); pushes go directly to z80Base like MZ80
 *   - HALT burns the rest of the timeslice; mz80ReleaseTimeslice()
 *   - one shared elapsed-tick counter (mz80GetElapsedTicks)
 * Full documented + undocumented instruction set (incl. X/Y flags and
 * MEMPTR), validated with ZEXDOC/ZEXALL.
 *
 * License: same terms as VAntAGE (free for non-commercial use, source
 * must accompany derived works).
 */
#include <stdint.h>
#include <string.h>
#include "mz80.h"

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

/* ------------------------------------------------------------------ */
/* MZ80 public globals                                                 */
/* ------------------------------------------------------------------ */
UINT16 z80pc;
UINT8 *z80Base;
UINT32 z80intAddr = 0x38;
UINT32 z80nmiAddr = 0x66;

/* ------------------------------------------------------------------ */
/* CPU state                                                           */
/* ------------------------------------------------------------------ */
typedef union { uint16_t w; struct { uint8_t l, h; } b; } pair;

static pair AF, BC, DE, HL, IX, IY, WZ;
static uint16_t SP, AF2, BC2, DE2, HL2;
/* By default cz80 reproduces MZ80 3.4's flag behaviour exactly (DAA via x86
   DAA/DAS, BIT without P/V, SLL flags taken before the inserted 1, ADD HL,HL
   half-carry bug, DD/FD CB rotates leaving S/Z/P alone, block I/O flags,
   LD IXh/IXl,IXh/IXl reading H/L), so games behave exactly as they did under
   DOS VAntAGE.  Build with -DCZ80_REAL_FLAGS for real-Z80 flags (ZEXALL). */
#ifndef CZ80_REAL_FLAGS
#define MZ80_FLAGS 1
#endif

static uint8_t I, R, iff1, iff2, IM, halted, intPending, haltHit;
static uint8_t intData;      /* global in MZ80 too (not per context) */

static struct MemoryReadByte  *memRead;
static struct MemoryWriteByte *memWrite;
static struct z80PortRead     *ioRead;
static struct z80PortWrite    *ioWrite;
static const uint8_t *rdPages, *wrPages;

static UINT32 dwElapsedTicks;
static int32_t cyclesRemaining;
/* MZ80's R model: R is only a stored byte; LD A,R returns the stored value
   and then refreshes its low 7 bits from a T-state counter (rCounter, kept
   in the context) using MZ80's exact (quirky) bookkeeping. */
static UINT32  rCounter, clockticks;
static int32_t origExec, lastRSample, eiTiming;
static int     inEI;          /* executing the instruction after EI: MZ80's edi==0 */
#define VIS_REM() (inEI ? 0 : cyclesRemaining)
static inline void sync_ticks(void)
{
   int32_t ex = origExec - VIS_REM();
   dwElapsedTicks += ex;
   rCounter += ex;
   origExec -= ex;
}
static int eiPending;

#define A  AF.b.h
#define F  AF.b.l
#define B  BC.b.h
#define C  BC.b.l
#define D  DE.b.h
#define E  DE.b.l
#define H  HL.b.h
#define L  HL.b.l

#define SF 0x80
#define ZF 0x40
#define YF 0x20
#define HF 0x10
#define XF 0x08
#define PF 0x04
#define VF 0x04
#define NF 0x02
#define CF 0x01

static uint8_t SZ[256], SZ_BIT[256], SZP[256], SZHV_inc[256], SZHV_dec[256];
static int tablesReady;

static void maketables(void)
{
   int i, p, b;
   for (i = 0; i < 256; i++) {
      p = 0;
      for (b = 0; b < 8; b++) if (i & (1 << b)) p++;
      SZ[i] = (i ? (i & SF) : ZF) | (i & (YF | XF));
      SZ_BIT[i] = (i ? (i & SF) : (ZF | PF)) | (i & (YF | XF));
      SZP[i] = SZ[i] | ((p & 1) ? 0 : PF);
      SZHV_inc[i] = SZ[i] | ((i == 0x80) ? VF : 0) | (((i & 0x0f) == 0x00) ? HF : 0);
      SZHV_dec[i] = SZ[i] | NF | ((i == 0x7f) ? VF : 0) | (((i & 0x0f) == 0x0f) ? HF : 0);
   }
   tablesReady = 1;
}

/* ------------------------------------------------------------------ */
/* Page tables: which 256-byte pages have any handler entry            */
/* ------------------------------------------------------------------ */
#define PAGECACHE 32
static struct { const void *list; uint8_t pages[256]; } pageCache[PAGECACHE];
static int pageCacheUsed;
static const uint8_t noPages[256];

static const uint8_t *getpages(const void *list, int isWrite)
{
   int i;
   uint8_t *pg;
   if (!list) return noPages;
   for (i = 0; i < pageCacheUsed; i++)
      if (pageCache[i].list == list) return pageCache[i].pages;
   if (pageCacheUsed < PAGECACHE) i = pageCacheUsed++;
   else i = PAGECACHE - 1;              /* should never happen */
   pageCache[i].list = list;
   pg = pageCache[i].pages;
   memset(pg, 0, 256);
   if (isWrite) {
      const struct MemoryWriteByte *m = list;
      for (; (m->lowAddr & 0xffff) != 0xffff; m++) {
         uint32_t lo = m->lowAddr & 0xffff, hi = m->highAddr & 0xffff, p;
         if (hi < lo) continue;
         for (p = lo >> 8; p <= (hi >> 8); p++) pg[p] = 1;
      }
   } else {
      const struct MemoryReadByte *m = list;
      for (; (m->lowAddr & 0xffff) != 0xffff; m++) {
         uint32_t lo = m->lowAddr & 0xffff, hi = m->highAddr & 0xffff, p;
         if (hi < lo) continue;
         for (p = lo >> 8; p <= (hi >> 8); p++) pg[p] = 1;
      }
   }
   return pg;
}

/* Public helper: call if a driver edits its handler lists at run time */
void cz80FlushPageCache(void)
{
   pageCacheUsed = 0;
   rdPages = getpages(memRead, 0);
   wrPages = getpages(memWrite, 1);
}

/* ------------------------------------------------------------------ */
/* Memory / IO access                                                  */
/* ------------------------------------------------------------------ */
static uint8_t rd_slow(uint16_t a)
{
   struct MemoryReadByte *m = memRead;
   for (; (m->lowAddr & 0xffff) != 0xffff; m++) {
      if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff)) {
         if (m->memoryCall) {
            sync_ticks();
            return m->memoryCall(a, m);
         }
         return ((UINT8 *)m->pUserArea)[a - m->lowAddr];
      }
   }
   return z80Base[a];
}

static void wr_slow(uint16_t a, uint8_t v)
{
   struct MemoryWriteByte *m = memWrite;
   for (; (m->lowAddr & 0xffff) != 0xffff; m++) {
      if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff)) {
         if (m->memoryCall) {
            sync_ticks();
            m->memoryCall(a, v, m);
         }
         else {
            ((UINT8 *)m->pUserArea)[a - m->lowAddr] = v;
#ifdef MZ80_FLAGS
            A = v;   /* MZ80 bug: directWriteHandler doesn't restore AX */
#endif
         }
         return;
      }
   }
   z80Base[a] = v;
}

static inline uint8_t RM(uint16_t a)
{
   if (rdPages[a >> 8]) return rd_slow(a);
   return z80Base[a];
}

static inline void WM(uint16_t a, uint8_t v)
{
   if (wrPages[a >> 8]) wr_slow(a, v);
   else z80Base[a] = v;
}

static inline uint16_t RM16(uint16_t a) { uint8_t lo = RM(a); return lo | (RM((uint16_t)(a + 1)) << 8); }
static inline void WM16(uint16_t a, uint16_t v) { WM(a, v & 0xff); WM((uint16_t)(a + 1), v >> 8); }

static uint8_t IN(uint16_t port)
{
   struct z80PortRead *p = ioRead;
   uint8_t pp = port & 0xff;         /* MZ80 build uses 8-bit port numbers */
   if (p)
      for (; p->lowIoAddr != 0xffff; p++)
         if (pp >= p->lowIoAddr && pp <= p->highIoAddr) {
            sync_ticks();
            return (uint8_t)p->IOCall(pp, p);
         }
   return 0xff;
}

static void OUT(uint16_t port, uint8_t v)
{
   struct z80PortWrite *p = ioWrite;
   uint8_t pp = port & 0xff;
   if (p)
      for (; p->lowIoAddr != 0xffff; p++)
         if (pp >= p->lowIoAddr && pp <= p->highIoAddr) {
            sync_ticks();
            p->IOCall(pp, v, p);
            return;
         }
}

/* Fetches come straight from z80Base (no handlers), as in MZ80. */
#define FETCH()   (z80Base[z80pc++])
#define FETCH16() (z80pc += 2, (uint16_t)(z80Base[(uint16_t)(z80pc - 2)] | (z80Base[(uint16_t)(z80pc - 1)] << 8)))

/* MZ80 word accesses (PUSH/POP, LD HL,(nn), LD (nn),HL, LD IX,(nn)) look up
   the handler for the low address only and send both bytes to that entry;
   if the low address has no entry the word goes straight to z80Base. */
static uint16_t RMW(uint16_t a)
{
   uint16_t a1 = (uint16_t)(a + 1);
   if (rdPages[a >> 8]) {
      struct MemoryReadByte *m = memRead;
      for (; (m->lowAddr & 0xffff) != 0xffff; m++)
         if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff)) {
            uint8_t lo;
            if (m->memoryCall) {
               sync_ticks();
               lo = m->memoryCall(a, m);
               return lo | (m->memoryCall(a1, m) << 8);
            }
            return ((UINT8 *)m->pUserArea)[a - m->lowAddr] |
                   (((UINT8 *)m->pUserArea)[a + 1 - m->lowAddr] << 8);
         }
   }
   return z80Base[a] | (z80Base[a1] << 8);
}
static void WMW(uint16_t a, uint16_t v)
{
   uint16_t a1 = (uint16_t)(a + 1);
   if (wrPages[a >> 8]) {
      struct MemoryWriteByte *m = memWrite;
      for (; (m->lowAddr & 0xffff) != 0xffff; m++)
         if (a >= (m->lowAddr & 0xffff) && a <= (m->highAddr & 0xffff)) {
            if (m->memoryCall) {
               sync_ticks();
               m->memoryCall(a, v & 0xff, m);
               m->memoryCall(a1, v >> 8, m);
            } else {
               ((UINT8 *)m->pUserArea)[a - m->lowAddr] = v & 0xff;
               ((UINT8 *)m->pUserArea)[a + 1 - m->lowAddr] = v >> 8;
            }
            return;
         }
   }
   z80Base[a] = v & 0xff;
   z80Base[a1] = v >> 8;
}
static inline void PUSH(uint16_t v) { SP -= 2; WMW(SP, v); }
static inline uint16_t POP(void) { uint16_t v = RMW(SP); SP += 2; return v; }
/* MZ80 does CALL/RST/RET/EX (SP),rr on z80Base directly, bypassing handlers */
static inline void SPUSH(uint16_t v) { SP -= 2; z80Base[SP] = v & 0xff; z80Base[(uint16_t)(SP + 1)] = v >> 8; }
static inline uint16_t SPOP(void) { uint16_t v = z80Base[SP] | (z80Base[(uint16_t)(SP + 1)] << 8); SP += 2; return v; }

/* ------------------------------------------------------------------ */
/* ALU                                                                 */
/* ------------------------------------------------------------------ */
static inline void ADD8(uint8_t v)  { unsigned r = A + v; F = SZ[r & 0xff] | ((r >> 8) & CF) | ((A ^ r ^ v) & HF) | (((v ^ A ^ 0x80) & (v ^ r) & 0x80) >> 5); A = (uint8_t)r; }
static inline void ADC8(uint8_t v)  { unsigned c = F & CF, r = A + v + c; F = SZ[r & 0xff] | ((r >> 8) & CF) | ((A ^ r ^ v) & HF) | (((v ^ A ^ 0x80) & (v ^ r) & 0x80) >> 5); A = (uint8_t)r; }
static inline void SUB8(uint8_t v)  { unsigned r = A - v; F = SZ[r & 0xff] | ((r >> 8) & CF) | NF | ((A ^ r ^ v) & HF) | (((v ^ A) & (A ^ r) & 0x80) >> 5); A = (uint8_t)r; }
static inline void SBC8(uint8_t v)  { unsigned c = F & CF, r = A - v - c; F = SZ[r & 0xff] | ((r >> 8) & CF) | NF | ((A ^ r ^ v) & HF) | (((v ^ A) & (A ^ r) & 0x80) >> 5); A = (uint8_t)r; }
static inline void AND8(uint8_t v)  { A &= v; F = SZP[A] | HF; }
static inline void XOR8(uint8_t v)  { A ^= v; F = SZP[A]; }
static inline void OR8(uint8_t v)   { A |= v; F = SZP[A]; }
static inline void CP8(uint8_t v)   { unsigned r = A - v; F = (SZ[r & 0xff] & (SF | ZF)) | (v & (YF | XF)) | ((r >> 8) & CF) | NF | ((A ^ r ^ v) & HF) | (((v ^ A) & (A ^ r) & 0x80) >> 5); }
static inline uint8_t INC8(uint8_t v) { v++; F = (F & CF) | SZHV_inc[v]; return v; }
static inline uint8_t DEC8(uint8_t v) { v--; F = (F & CF) | SZHV_dec[v]; return v; }

static inline uint16_t ADD16(uint16_t a, uint16_t b)
{
   uint32_t r = a + b;
   WZ.w = a + 1;
   F = (F & (SF | ZF | VF)) | (((a ^ r ^ b) >> 8) & HF) | ((r >> 16) & CF) | ((r >> 8) & (YF | XF));
   return (uint16_t)r;
}
static inline void ADC16(uint16_t v)
{
   uint32_t r = HL.w + v + (F & CF);
   WZ.w = HL.w + 1;
   F = (((HL.w ^ r ^ v) >> 8) & HF) | ((r >> 16) & CF) | ((r >> 8) & (SF | YF | XF)) | ((r & 0xffff) ? 0 : ZF) | (((v ^ HL.w ^ 0x8000) & (v ^ r) & 0x8000) >> 13);
   HL.w = (uint16_t)r;
}
static inline void SBC16(uint16_t v)
{
   uint32_t r = HL.w - v - (F & CF);
   WZ.w = HL.w + 1;
   F = (((HL.w ^ r ^ v) >> 8) & HF) | NF | ((r >> 16) & CF) | ((r >> 8) & (SF | YF | XF)) | ((r & 0xffff) ? 0 : ZF) | (((v ^ HL.w) & (HL.w ^ r) & 0x8000) >> 13);
   HL.w = (uint16_t)r;
}

static inline uint8_t RLC(uint8_t v) { uint8_t r = (v << 1) | (v >> 7); F = SZP[r] | (v >> 7); return r; }
static inline uint8_t RRC(uint8_t v) { uint8_t r = (v >> 1) | (v << 7); F = SZP[r] | (v & 1); return r; }
static inline uint8_t RL(uint8_t v)  { uint8_t r = (v << 1) | (F & CF); F = SZP[r] | (v >> 7); return r; }
static inline uint8_t RR(uint8_t v)  { uint8_t r = (v >> 1) | (F << 7); F = SZP[r] | (v & 1); return r; }
static inline uint8_t SLA(uint8_t v) { uint8_t r = v << 1; F = SZP[r] | (v >> 7); return r; }
static inline uint8_t SRA(uint8_t v) { uint8_t r = (v >> 1) | (v & 0x80); F = SZP[r] | (v & 1); return r; }
#ifdef MZ80_FLAGS
static inline uint8_t SLL(uint8_t v) { uint8_t r = v << 1; F = (SZP[r] & ~(YF | XF)) | (v >> 7); return r | 1; }
#else
static inline uint8_t SLL(uint8_t v) { uint8_t r = (v << 1) | 1; F = SZP[r] | (v >> 7); return r; }
#endif
static inline uint8_t SRL(uint8_t v) { uint8_t r = v >> 1; F = SZP[r] | (v & 1); return r; }

static inline uint8_t CBOP(int op, uint8_t v)
{
   switch (op & 0x38) {
   case 0x00: return RLC(v);
   case 0x08: return RRC(v);
   case 0x10: return RL(v);
   case 0x18: return RR(v);
   case 0x20: return SLA(v);
   case 0x28: return SRA(v);
   case 0x30: return SLL(v);
   default:   return SRL(v);
   }
}

static inline void ALU(int op, uint8_t v)
{
   switch (op & 0x38) {
   case 0x00: ADD8(v); break;
   case 0x08: ADC8(v); break;
   case 0x10: SUB8(v); break;
   case 0x18: SBC8(v); break;
   case 0x20: AND8(v); break;
   case 0x28: XOR8(v); break;
   case 0x30: OR8(v);  break;
   default:   CP8(v);  break;
   }
}

#ifdef MZ80_FLAGS
/* MZ80 runs the x86 DAA/DAS instruction on the Z80 flags */
static void DAA(void)
{
   uint8_t a = A, oa = A;
   int cf = 0, hf;
   int ocf = F & CF;
   if (F & NF) {
      if (((a & 0xf) > 9) || (F & HF)) { cf = ocf | (a < 6); a -= 6; hf = 1; } else hf = 0;
      if ((oa > 0x99) || ocf) { a -= 0x60; cf = 1; }
   } else {
      if (((a & 0xf) > 9) || (F & HF)) { cf = ocf | (a > 0xf9); a += 6; hf = 1; } else hf = 0;
      if ((oa > 0x99) || ocf) { a += 0x60; cf = 1; } else cf = 0;
   }
   F = (F & (YF | XF | NF)) | (SZP[a] & (SF | ZF | PF)) | (hf ? HF : 0) | (cf ? CF : 0);
   A = a;
}
#else
static void DAA(void)
{
   uint8_t a = A;
   if (F & NF) {
      if ((F & HF) || ((A & 0xf) > 9)) a -= 6;
      if ((F & CF) || (A > 0x99)) a -= 0x60;
   } else {
      if ((F & HF) || ((A & 0xf) > 9)) a += 6;
      if ((F & CF) || (A > 0x99)) a += 0x60;
   }
   F = (F & (CF | NF)) | (A > 0x99) | ((A ^ a) & HF) | SZP[a];
   A = a;
}
#endif

#ifdef MZ80_FLAGS
#define BITF(v, b, xy) (F = (F & (CF | YF | XF)) | HF | (SZ[(v) & (1 << (b))] & (SF | ZF)))
#else
#define BITF(v, b, xy) (F = (F & CF) | HF | (SZ_BIT[(v) & (1 << (b))] & ~(YF | XF)) | ((xy) & (YF | XF)))
#endif

/* condition codes for op bits 5..3 */
static inline int COND(int cc)
{
   switch (cc) {
   case 0: return !(F & ZF);
   case 1: return F & ZF;
   case 2: return !(F & CF);
   case 3: return F & CF;
   case 4: return !(F & PF);
   case 5: return F & PF;
   case 6: return !(F & SF);
   default: return F & SF;
   }
}

/* register access by 3-bit code (6 = (HL) handled by caller) */
static inline uint8_t GETR(int r)
{
   switch (r) {
   case 0: return B; case 1: return C; case 2: return D; case 3: return E;
   case 4: return H; case 5: return L; case 7: return A;
   }
   return 0;
}
static inline void SETR(int r, uint8_t v)
{
   switch (r) {
   case 0: B = v; break; case 1: C = v; break; case 2: D = v; break; case 3: E = v; break;
   case 4: H = v; break; case 5: L = v; break; case 7: A = v; break;
   }
}

/* ------------------------------------------------------------------ */
/* CB prefix                                                           */
/* ------------------------------------------------------------------ */

/* Opcodes MZ80 3.4 rejects as invalid (measured against the original asm).
   mz80exec() stops and returns the PC MZ80 reports; VAntAGE's exec() then
   skips one byte and carries on, exactly as under DOS. */
static const uint8_t inv_ix[32]   = {0xff,0xfd,0xff,0xfd,0x81,0x81,0x8f,0xfd,0x8f,0x8f,0x8f,0x8f,0x00,0x00,0x40,0x8f,0x8f,0x8f,0x8f,0x8f,0x8f,0x8f,0x8f,0x8f,0xff,0xf7,0xff,0xff,0xd5,0xfd,0xff,0xfd};
static const uint8_t inv_ed[32]   = {0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x50,0x30,0x30,0x70,0x78,0xf3,0xf0,0xff,0xff,0xff,0xff,0xf0,0xf0,0xf0,0xf0,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
static const uint8_t inv_ixcb[32] = {0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xff,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf,0xbf};
#ifdef MZ80_FLAGS
#define INVALID(t, op) ((t)[(op) >> 3] & (1 << ((op) & 7)))
#else
#define INVALID(t, op) 0          /* real-Z80 mode: every opcode executes */
#endif
#define CZ_INVALID (-1000)

static int exec_cb(void)
{
   int op = FETCH();
   int r = op & 7;
   uint8_t v;
   if (r == 6) {
      v = RM(HL.w);
      if ((op & 0xc0) == 0x40) {            /* BIT b,(HL) */
         BITF(v, (op >> 3) & 7, WZ.b.h);
         return 12;
      }
      if (op < 0x40) v = CBOP(op, v);
      else if (op < 0x80) ;
      else if (op < 0xc0) v &= ~(1 << ((op >> 3) & 7));
      else v |= (1 << ((op >> 3) & 7));
      WM(HL.w, v);
      return 15;
   }
   v = GETR(r);
   if (op < 0x40) SETR(r, CBOP(op, v));
   else if (op < 0x80) BITF(v, (op >> 3) & 7, v);
   else if (op < 0xc0) SETR(r, v & ~(1 << ((op >> 3) & 7)));
   else SETR(r, v | (1 << ((op >> 3) & 7)));
   return 8;
}

/* ------------------------------------------------------------------ */
/* ED prefix                                                           */
/* ------------------------------------------------------------------ */
static int exec_ed(void)
{
   int op = FETCH();
   uint8_t v, n;
   uint16_t t;
   if (INVALID(inv_ed, op)) { z80pc -= 2; return CZ_INVALID; }
   switch (op) {
   /* IN r,(C) */
   case 0x40: case 0x48: case 0x50: case 0x58: case 0x60: case 0x68: case 0x70: case 0x78:
      WZ.w = BC.w + 1;
      v = IN(BC.w);
      F = (F & CF) | SZP[v];
      if (op != 0x70) SETR((op >> 3) & 7, v);
      return 12;
   /* OUT (C),r */
   case 0x41: case 0x49: case 0x51: case 0x59: case 0x61: case 0x69: case 0x71: case 0x79:
      WZ.w = BC.w + 1;
      OUT(BC.w, op == 0x71 ? 0 : GETR((op >> 3) & 7));
      return 12;
   case 0x42: SBC16(BC.w); return 15;
   case 0x52: SBC16(DE.w); return 15;
   case 0x62: SBC16(HL.w); return 15;
   case 0x72: SBC16(SP);   return 15;
   case 0x4a: ADC16(BC.w); return 15;
   case 0x5a: ADC16(DE.w); return 15;
   case 0x6a: ADC16(HL.w); return 15;
   case 0x7a: ADC16(SP);   return 15;
   case 0x43: t = FETCH16(); WM16(t, BC.w); WZ.w = t + 1; return 20;
   case 0x53: t = FETCH16(); WM16(t, DE.w); WZ.w = t + 1; return 20;
   case 0x63: t = FETCH16(); WM16(t, HL.w); WZ.w = t + 1; return 20;
   case 0x73: t = FETCH16(); WM16(t, SP);   WZ.w = t + 1; return 20;
   case 0x4b: t = FETCH16(); BC.w = RM16(t); WZ.w = t + 1; return 20;
   case 0x5b: t = FETCH16(); DE.w = RM16(t); WZ.w = t + 1; return 20;
   case 0x6b: t = FETCH16(); HL.w = RM16(t); WZ.w = t + 1; return 20;
   case 0x7b: t = FETCH16(); SP = RM16(t);   WZ.w = t + 1; return 20;
   /* NEG */
   case 0x44: case 0x4c: case 0x54: case 0x5c: case 0x64: case 0x6c: case 0x74: case 0x7c:
      v = A; A = 0; SUB8(v); return 8;
   /* RETN / RETI */
   case 0x45: case 0x55: case 0x5d: case 0x65: case 0x6d: case 0x75: case 0x7d:
      z80pc = SPOP(); WZ.w = z80pc; iff1 = iff2; return 14;     /* RETN */
   case 0x4d:
      z80pc = SPOP(); WZ.w = z80pc; return 14;                  /* RETI: MZ80 leaves IFFs */
   /* IM */
   case 0x46: case 0x4e: case 0x66: case 0x6e: IM = 0; return 8;
   case 0x56: case 0x76: IM = 1; z80intAddr = 0x38; return 8;
   case 0x5e: case 0x7e: IM = 2; return 8;
   case 0x47: I = A; return 9;
   case 0x4f: R = A; return 9;
   case 0x57: A = I; return 9;                 /* MZ80: flags untouched */
   case 0x5f: {
      int32_t now = VIS_REM();
      UINT32 v = (UINT32)(lastRSample - now) + rCounter;
      A = R;
      F = (F & 0x29) | (SZ[A] & 0xc0) | (iff2 ? PF : 0);
      R = (R & 0x80) | ((v >> 2) & 0x7f);
      lastRSample = now;
      return 9;
   }
   case 0x67: /* RRD */
      n = RM(HL.w); WZ.w = HL.w + 1;
      v = (n >> 4) | (A << 4);
      A = (A & 0xf0) | (n & 0x0f);
#ifdef MZ80_FLAGS
      F = (F & (CF | YF | XF)) | (SZP[A] & (SF | ZF | PF));
#else
      F = (F & CF) | SZP[A];
#endif
      WM(HL.w, v);
      return 18;
   case 0x6f: /* RLD */
      n = RM(HL.w); WZ.w = HL.w + 1;
      v = (n << 4) | (A & 0x0f);
      A = (A & 0xf0) | (n >> 4);
#ifdef MZ80_FLAGS
      F = (F & (CF | YF | XF)) | (SZP[A] & (SF | ZF | PF));
#else
      F = (F & CF) | SZP[A];
#endif
      WM(HL.w, v);
      return 18;
   /* block transfer */
   case 0xa0: case 0xa8: case 0xb0: case 0xb8: {     /* LDI LDD LDIR LDDR */
      int dec = op & 8;
      v = RM(HL.w);
      WM(DE.w, v);
      if (dec) { HL.w--; DE.w--; } else { HL.w++; DE.w++; }
      BC.w--;
      n = v + A;
      F = (F & (SF | ZF | CF)) | (BC.w ? VF : 0) | (n & XF) | ((n << 4) & YF);
      /* MZ80 timing: 16 T-states per byte even while repeating (the real
         chip takes 21). VAntAGE's drivers were tuned against MZ80 and at
         least The Glob's protection depends on this. */
      if ((op & 0x10) && BC.w) { z80pc -= 2; WZ.w = z80pc + 1; return 16; }
      return 16;
   }
   case 0xa1: case 0xa9: case 0xb1: case 0xb9: {     /* CPI CPD CPIR CPDR */
      int dec = op & 8;
      uint8_t res;
      v = RM(HL.w);
      res = A - v;
      if (dec) { HL.w--; WZ.w--; } else { HL.w++; WZ.w++; }
      BC.w--;
      F = (F & CF) | (SZ[res] & ~(YF | XF)) | ((A ^ v ^ res) & HF) | NF;
      if (F & HF) res -= 1;
      if (res & 0x02) F |= YF;
      if (res & 0x08) F |= XF;
      if (BC.w) F |= VF;
      if ((op & 0x10) && BC.w && !(F & ZF)) { z80pc -= 2; WZ.w = z80pc + 1; return 21; }
      return 16;
   }
   case 0xa2: case 0xaa: case 0xb2: case 0xba: {     /* INI IND INIR INDR */
      int dec = op & 8;
      unsigned k;
      v = IN(BC.w);
      WZ.w = dec ? BC.w - 1 : BC.w + 1;
      B--;
      WM(HL.w, v);
      if (dec) HL.w--; else HL.w++;
#ifdef MZ80_FLAGS
      (void)k;
      if ((op & 0x10) && B) { z80pc -= 2; return 21; }
      F = (F & ~ZF) | (B ? 0 : ZF) | NF;
#else
      k = (unsigned)v + (uint8_t)(dec ? C - 1 : C + 1);
      F = SZ[B] | ((v & 0x80) ? NF : 0) | ((k > 255) ? (HF | CF) : 0) | (SZP[(uint8_t)(k & 7) ^ B] & PF);
      if ((op & 0x10) && B) { z80pc -= 2; return 21; }
#endif
      return 16;
   }
   case 0xa3: case 0xab: case 0xb3: case 0xbb: {     /* OUTI OUTD OTIR OTDR */
      int dec = op & 8;
      unsigned k;
      v = RM(HL.w);
      B--;
      WZ.w = dec ? BC.w - 1 : BC.w + 1;
      OUT(BC.w, v);
      if (dec) HL.w--; else HL.w++;
#ifdef MZ80_FLAGS
      (void)k;
      if ((op & 0x10) && B) { z80pc -= 2; return 21; }
      F = (F & ~ZF) | (B ? 0 : ZF) | NF;
#else
      k = (unsigned)v + L;
      F = SZ[B] | ((v & 0x80) ? NF : 0) | ((k > 255) ? (HF | CF) : 0) | (SZP[(uint8_t)(k & 7) ^ B] & PF);
      if ((op & 0x10) && B) { z80pc -= 2; return 21; }
#endif
      return 16;
   }
   default:
      return 8;   /* undefined ED xx = 8 T-state NOP */
   }
}

/* ------------------------------------------------------------------ */
/* DD / FD prefix (index register passed by pointer)                   */
/* ------------------------------------------------------------------ */
static int exec_main(int op);

static int exec_index(pair *XY)
{
   int op = FETCH();
   uint16_t ea, t;
   uint8_t v;
   int r;

#define EA() (ea = XY->w + (int8_t)FETCH(), WZ.w = ea)
#define XH XY->b.h
#define XL XY->b.l

   if (INVALID(inv_ix, op)) { z80pc -= 2; return CZ_INVALID; }
   if (op == 0xcb && INVALID(inv_ixcb, z80Base[(uint16_t)(z80pc + 1)])) {
      z80pc += 0;                     /* MZ80 reports the displacement byte */
      return CZ_INVALID;
   }
   switch (op) {
   case 0x09: XY->w = ADD16(XY->w, BC.w); return 15;
   case 0x19: XY->w = ADD16(XY->w, DE.w); return 15;
#ifdef MZ80_FLAGS
   case 0x29: XY->w = ADD16(XY->w, XY->w); F &= ~HF; return 15;   /* MZ80: H always 0 */
#else
   case 0x29: XY->w = ADD16(XY->w, XY->w); return 15;
#endif
   case 0x39: XY->w = ADD16(XY->w, SP); return 15;
   case 0x21: XY->w = FETCH16(); return 14;
   case 0x22: t = FETCH16(); WM16(t, XY->w); WZ.w = t + 1; return 20;
   case 0x2a: t = FETCH16(); XY->w = RMW(t); WZ.w = t + 1; return 20;
   case 0x23: XY->w++; return 10;
   case 0x2b: XY->w--; return 10;
   /* undocumented IXh/IXl forms use MZ80's timing (9 T-states) */
   case 0x24: XH = INC8(XH); return 9;
   case 0x25: XH = DEC8(XH); return 9;
   case 0x2c: XL = INC8(XL); return 9;
   case 0x2d: XL = DEC8(XL); return 9;
   case 0x26: XH = FETCH(); return 9;
   case 0x2e: XL = FETCH(); return 9;
   case 0x34: EA(); WM(ea, INC8(RM(ea))); return 23;
   case 0x35: EA(); WM(ea, DEC8(RM(ea))); return 23;
   case 0x36: EA(); v = FETCH(); WM(ea, v); return 19;
   case 0xe1: XY->w = POP(); return 14;
   case 0xe5: PUSH(XY->w); return 15;
   case 0xe3: t = z80Base[SP] | (z80Base[(uint16_t)(SP + 1)] << 8); z80Base[SP] = XY->w & 0xff; z80Base[(uint16_t)(SP + 1)] = XY->w >> 8; XY->w = t; WZ.w = t; return 23;
   case 0xe9: z80pc = XY->w; return 8;
   case 0xf9: SP = XY->w; return 10;
   case 0xcb: {
      int cop, bit;
      EA();
      cop = FETCH();
      v = RM(ea);
      r = cop & 7;
      bit = (cop >> 3) & 7;
      if ((cop & 0xc0) == 0x40) {
         BITF(v, bit, ea >> 8);
         return 20;
      }
#ifdef MZ80_FLAGS
      if (cop < 0x20) {              /* MZ80: x86 rol/ror/rcl/rcr leave S/Z/P */
         uint8_t f0 = F & (SF | ZF | PF);
         v = CBOP(cop, v);
         F = f0 | (F & CF);
      } else
#endif
      if (cop < 0x40) v = CBOP(cop, v);
      else if (cop < 0xc0) v &= ~(1 << bit);
      else v |= (1 << bit);
      WM(ea, v);
      if (r != 6) SETR(r, v);        /* undocumented copy to register */
      return 23;
   }
   case 0xdd: case 0xfd: case 0xed:
      /* prefix followed by another prefix: the first acts as a NOP */
      z80pc--;
      return 4;
   }

   /* LD r,r' family with IXh/IXl and (IX+d) */
   if (op >= 0x40 && op <= 0x7f && op != 0x76) {
      int dst = (op >> 3) & 7, src = op & 7;
      if (src == 6) { EA(); SETR(dst, RM(ea)); return 19; }
      if (dst == 6) { EA(); WM(ea, GETR(src)); return 19; }
      if (src != 4 && src != 5 && dst != 4 && dst != 5)
         return exec_main(op);        /* prefix has no effect (MZ80: free) */
#ifdef MZ80_FLAGS
      if ((dst == 4 || dst == 5) && (src == 4 || src == 5))
         v = (src == 4) ? H : L;     /* MZ80 bug: DD 64/65/6C/6D read H/L */
      else
#endif
      v = (src == 4) ? XH : (src == 5) ? XL : GETR(src);
      if (dst == 4) XH = v; else if (dst == 5) XL = v; else SETR(dst, v);
      return 9;
   }
   /* ALU ops */
   if (op >= 0x80 && op <= 0xbf) {
      int src = op & 7;
      if (src == 6) { EA(); ALU(op, RM(ea)); return 19; }
      if (src != 4 && src != 5)
         return exec_main(op);        /* prefix has no effect (MZ80: free) */
      v = (src == 4) ? XH : (src == 5) ? XL : GETR(src);
      ALU(op, v);
      return 9;
   }
   /* anything else: the prefix is ignored. MZ80 reports it as an invalid
      instruction and VAntAGE's exec() skips the byte, so it costs nothing. */
   return exec_main(op);
#undef EA
#undef XH
#undef XL
}

/* ------------------------------------------------------------------ */
/* Unprefixed opcodes                                                  */
/* ------------------------------------------------------------------ */
static int exec_main(int op)
{
   uint8_t v;
   uint16_t t;

   switch (op) {
   case 0x00: return 4;
   case 0x01: BC.w = FETCH16(); return 10;
   case 0x11: DE.w = FETCH16(); return 10;
   case 0x21: HL.w = FETCH16(); return 10;
   case 0x31: SP = FETCH16(); return 10;
   case 0x02: WM(BC.w, A); WZ.b.l = BC.w + 1; WZ.b.h = A; return 7;
   case 0x12: WM(DE.w, A); WZ.b.l = DE.w + 1; WZ.b.h = A; return 7;
   case 0x0a: A = RM(BC.w); WZ.w = BC.w + 1; return 7;
   case 0x1a: A = RM(DE.w); WZ.w = DE.w + 1; return 7;
   case 0x22: t = FETCH16(); WMW(t, HL.w); WZ.w = t + 1; return 16;
   case 0x2a: t = FETCH16(); HL.w = RMW(t); WZ.w = t + 1; return 16;
   case 0x32: t = FETCH16(); WM(t, A); WZ.b.l = t + 1; WZ.b.h = A; return 13;
   case 0x3a: t = FETCH16(); A = RM(t); WZ.w = t + 1; return 13;
   case 0x03: BC.w++; return 6;
   case 0x13: DE.w++; return 6;
   case 0x23: HL.w++; return 6;
   case 0x33: SP++; return 6;
   case 0x0b: BC.w--; return 6;
   case 0x1b: DE.w--; return 6;
   case 0x2b: HL.w--; return 6;
   case 0x3b: SP--; return 6;
   case 0x04: B = INC8(B); return 4;
   case 0x0c: C = INC8(C); return 4;
   case 0x14: D = INC8(D); return 4;
   case 0x1c: E = INC8(E); return 4;
   case 0x24: H = INC8(H); return 4;
   case 0x2c: L = INC8(L); return 4;
   case 0x3c: A = INC8(A); return 4;
   case 0x34: WM(HL.w, INC8(RM(HL.w))); return 11;
   case 0x05: B = DEC8(B); return 4;
   case 0x0d: C = DEC8(C); return 4;
   case 0x15: D = DEC8(D); return 4;
   case 0x1d: E = DEC8(E); return 4;
   case 0x25: H = DEC8(H); return 4;
   case 0x2d: L = DEC8(L); return 4;
   case 0x3d: A = DEC8(A); return 4;
   case 0x35: WM(HL.w, DEC8(RM(HL.w))); return 11;
   case 0x06: B = FETCH(); return 7;
   case 0x0e: C = FETCH(); return 7;
   case 0x16: D = FETCH(); return 7;
   case 0x1e: E = FETCH(); return 7;
   case 0x26: H = FETCH(); return 7;
   case 0x2e: L = FETCH(); return 7;
   case 0x3e: A = FETCH(); return 7;
   case 0x36: v = FETCH(); WM(HL.w, v); return 10;
   case 0x07: A = (A << 1) | (A >> 7); F = (F & (SF | ZF | PF)) | (A & (YF | XF | CF)); return 4;
   case 0x0f: F = (F & (SF | ZF | PF)) | (A & CF); A = (A >> 1) | (A << 7); F |= (A & (YF | XF)); return 4;
   case 0x17: v = (A << 1) | (F & CF); F = (F & (SF | ZF | PF)) | ((A >> 7) & CF) | (v & (YF | XF)); A = v; return 4;
   case 0x1f: v = (A >> 1) | (F << 7); F = (F & (SF | ZF | PF)) | (A & CF) | (v & (YF | XF)); A = v; return 4;
   case 0x08: t = AF.w; AF.w = AF2; AF2 = t; return 4;
   case 0x09: HL.w = ADD16(HL.w, BC.w); return 11;
   case 0x19: HL.w = ADD16(HL.w, DE.w); return 11;
#ifdef MZ80_FLAGS
   case 0x29: { uint16_t o = HL.w; HL.w = ADD16(o, o); F = (F & ~HF) | ((o >> 8) & HF); return 11; }
#else
   case 0x29: HL.w = ADD16(HL.w, HL.w); return 11;
#endif
   case 0x39: HL.w = ADD16(HL.w, SP); return 11;
   case 0x10: /* DJNZ */
      v = FETCH();
      if (--B) { z80pc += (int8_t)v; WZ.w = z80pc; return 13; }
      return 8;
   case 0x18: v = FETCH();
#ifdef MZ80_FLAGS
      if (v == 0xfe) {                 /* MZ80: JR to self burns the slice */
         z80pc -= 2; haltHit = 1; return 0;
      }
#endif
      z80pc += (int8_t)v; WZ.w = z80pc; return 12;
   case 0x20: case 0x28: case 0x30: case 0x38:
      v = FETCH();
      if (COND((op >> 3) & 3)) { z80pc += (int8_t)v; WZ.w = z80pc; return 12; }
      return 7;
   case 0x27: DAA(); return 4;
   case 0x2f: A ^= 0xff; F = (F & (SF | ZF | PF | CF)) | HF | NF | (A & (YF | XF)); return 4;
   case 0x37: F = (F & (SF | ZF | PF)) | CF | (A & (YF | XF)); return 4;
   case 0x3f: F = ((F & (SF | ZF | PF | CF)) | ((F & CF) << 4) | (A & (YF | XF))) ^ CF; return 4;
   case 0x76: /* HALT */
      halted = 1;
      haltHit = 1;
      return 4;
   /* ---- 0xC0..0xFF ---- */
   case 0xc0: case 0xc8: case 0xd0: case 0xd8: case 0xe0: case 0xe8: case 0xf0: case 0xf8:
      if (COND((op >> 3) & 7)) { z80pc = SPOP(); WZ.w = z80pc; return 11; }
      return 5;
   case 0xc9: z80pc = SPOP(); WZ.w = z80pc; return 10;
   case 0xc1: BC.w = POP(); return 10;
   case 0xd1: DE.w = POP(); return 10;
   case 0xe1: HL.w = POP(); return 10;
   case 0xf1: AF.w = POP(); return 10;
   case 0xc5: PUSH(BC.w); return 11;
   case 0xd5: PUSH(DE.w); return 11;
   case 0xe5: PUSH(HL.w); return 11;
   case 0xf5: PUSH(AF.w); return 11;
   case 0xc2: case 0xca: case 0xd2: case 0xda: case 0xe2: case 0xea: case 0xf2: case 0xfa:
      t = FETCH16(); WZ.w = t;
      if (COND((op >> 3) & 7)) z80pc = t;
      return 10;
   case 0xc3: t = FETCH16(); z80pc = t; WZ.w = t; return 10;
   case 0xc4: case 0xcc: case 0xd4: case 0xdc: case 0xe4: case 0xec: case 0xf4: case 0xfc:
      t = FETCH16(); WZ.w = t;
      if (COND((op >> 3) & 7)) { SPUSH(z80pc); z80pc = t; return 17; }
      return 10;
   case 0xcd: t = FETCH16(); WZ.w = t; SPUSH(z80pc); z80pc = t; return 17;
   case 0xc6: case 0xce: case 0xd6: case 0xde: case 0xe6: case 0xee: case 0xf6: case 0xfe:
      ALU(op, FETCH()); return 7;
   case 0xc7: case 0xcf: case 0xd7: case 0xdf: case 0xe7: case 0xef: case 0xf7: case 0xff:
      SPUSH(z80pc); z80pc = op & 0x38; WZ.w = z80pc; return 11;
   case 0xcb: return exec_cb();
   case 0xed: return exec_ed();
   case 0xdd: return exec_index(&IX);
   case 0xfd: return exec_index(&IY);
   case 0xd3: v = FETCH(); OUT((A << 8) | v, A); WZ.b.l = v + 1; WZ.b.h = A; return 11;
   case 0xdb: v = FETCH(); WZ.w = ((A << 8) | v) + 1; A = IN((A << 8) | v); return 11;
   case 0xd9: t = BC.w; BC.w = BC2; BC2 = t; t = DE.w; DE.w = DE2; DE2 = t; t = HL.w; HL.w = HL2; HL2 = t; return 4;
   case 0xe3: t = z80Base[SP] | (z80Base[(uint16_t)(SP + 1)] << 8); z80Base[SP] = L; z80Base[(uint16_t)(SP + 1)] = H; HL.w = t; WZ.w = t; return 19;
   case 0xe9: z80pc = HL.w; return 4;
   case 0xeb: t = DE.w; DE.w = HL.w; HL.w = t; return 4;
   case 0xf3: iff1 = 0; return 4;                  /* MZ80: IFF1 only */
   case 0xf9: SP = HL.w; return 6;
   case 0xfb: iff1 = 1; eiPending = 1; return 4;   /* MZ80: IFF1 only */
   }

   /* 0x40..0x7f LD r,r' */
   if (op >= 0x40 && op <= 0x7f) {
      int dst = (op >> 3) & 7, src = op & 7;
      if (src == 6) { SETR(dst, RM(HL.w)); return 7; }
      if (dst == 6) { WM(HL.w, GETR(src)); return 7; }
      SETR(dst, GETR(src));
      return 4;
   }
   /* 0x80..0xbf ALU A,r */
   if ((op & 7) == 6) { ALU(op, RM(HL.w)); return 7; }
   ALU(op, GETR(op & 7));
   return 4;
}

/* MZ80 X/Y (bits 3,5) flag behaviour per opcode, measured from the original
   asm core: K = bits keep their old value, Z = bits cleared, . = leave. */
static const char xy_main[257] =
   "KKKKZZKZ.KKKZZKZKKKKZZKZKKKKZZKZKKKKZZKKKKKKZZKKKKKKZZKKKKKKZZKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK.KKKKKKKKK"
   "ZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZ"
   "KKKKKKZKKKK.KKZKKKKKKKZKKKKKK.ZKKKKKKKZKKKKKK.ZKK.KKKKZKKKK.K.ZK";
static const char xy_cb[257] =
   "ZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZ"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK";
static const char xy_dd[257] =
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKZZKKKKKKZZKKKKKKZZKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZK"
   "KKKKKKKKKKK.KKKKKKKKKKKKKKKKK.KKKKKKKKKKKKKKK.KKKKKKKKKKKKKKK.KK";
static const char xy_ed[257] =
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKZKZKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK";
static const char xy_fd[257] =
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKZZKKKKKKZZKKKKKKZZKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZKKKKKZZZK"
   "KKKKKKKKKKK.KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK";
static const char xy_ddcb[257] =
   "KKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKZKKKKKKKKKKKKKKKZK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK"
   "KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK";

static inline int step(void)
{
#ifdef MZ80_FLAGS
   uint8_t op = z80Base[z80pc], f0 = F;
   char k;
   int c;
   switch (op) {
   case 0xcb: k = xy_cb[z80Base[(uint16_t)(z80pc + 1)]]; break;
   case 0xed: k = xy_ed[z80Base[(uint16_t)(z80pc + 1)]]; break;
   case 0xdd: case 0xfd: {
      uint8_t o2 = z80Base[(uint16_t)(z80pc + 1)];
      k = (o2 == 0xcb) ? xy_ddcb[z80Base[(uint16_t)(z80pc + 3)]]
                       : (op == 0xdd ? xy_dd : xy_fd)[o2];
      break;
   }
   default: k = xy_main[op]; break;
   }
   z80pc++;
   c = exec_main(op);
   if (k == 'K') F = (F & ~(YF | XF)) | (f0 & (YF | XF));
   else if (k == 'Z') F &= ~(YF | XF);
   return c;
#else
   return exec_main(FETCH());
#endif
}

/* ------------------------------------------------------------------ */
/* Interrupts                                                          */
/* ------------------------------------------------------------------ */
static const uint8_t intModeTStates[3] = { 13, 11, 11 };

static int take_int(uint8_t data)
{
   uint16_t sp;
   intPending = 0;
   halted = 0;
   /* MZ80 writes the return address straight into z80Base */
   sp = SP - 2;
   SP = sp;
   z80Base[sp] = z80pc & 0xff;
   z80Base[(uint16_t)(sp + 1)] = z80pc >> 8;
   if (IM >= 2) {
      uint16_t vec = (I << 8) | data;
      z80pc = z80Base[vec] | (z80Base[(uint16_t)(vec + 1)] << 8);
   } else {
      z80pc = (uint16_t)z80intAddr;
   }
   WZ.w = z80pc;
   return intModeTStates[IM > 2 ? 2 : IM];
}

UINT32 mz80int(UINT32 data)
{
   int c;
   halted = 0;
   if (!iff1) {
      intPending = 1;
      intData = (uint8_t)data;
      return 0xffffffff;
   }
   iff1 = iff2 = 0;
   c = take_int((uint8_t)data);
   dwElapsedTicks += c;
   rCounter += c;
   return 0;
}

UINT32 mz80nmi(void)
{
   uint16_t sp;
   halted = 0;
   iff2 = iff1;
   iff1 = 0;
   sp = SP - 2;
   SP = sp;
   z80Base[sp] = z80pc & 0xff;
   z80Base[(uint16_t)(sp + 1)] = z80pc >> 8;
   z80pc = (uint16_t)z80nmiAddr;
   dwElapsedTicks += 11;
   rCounter += 11;
   return 0;
}

void mz80ClearPendingInterrupt(void)
{
   intPending = 0;
}

/* ------------------------------------------------------------------ */
/* Execution                                                           */
/* ------------------------------------------------------------------ */
/* MZ80 causeInternalInterrupt: clears HALT, takes the pending interrupt if
   IFF1 is set but (unlike a real Z80) leaves IFF1/IFF2 alone, and counts the
   T-states in R twice (once here, once at exit). */
static void internal_int(void)
{
   int c;
   halted = 0;
   if (!iff1) return;
   c = take_int(intData);
   cyclesRemaining -= c;
   rCounter += c;
}

/* Mirrors MZ80's dispatch loop: an instruction is always dispatched, and
   execution continues while the remaining count is >= 0. */
UINT32 mz80exec(UINT32 cycles)
{
   int c;

   inEI = 0;
   lastRSample = origExec = cyclesRemaining = (int32_t)cycles;
   if (halted) {
      rCounter += cycles;
      dwElapsedTicks += cycles;
      cyclesRemaining = 0;
      return 0x80000000;
   }

   if (intPending) internal_int();

   for (;;) {
      haltHit = 0;
      c = step();
      if (c == CZ_INVALID) {           /* MZ80: invalidIns -> emulateEnd */
         inEI = 0;                     /* (no tick bookkeeping on this path) */
         cyclesRemaining = 0;
         return z80pc;
      }
      if (haltHit) cyclesRemaining = 0;        /* xor edi,edi; jmp noMoreExec */
      else cyclesRemaining -= c;

      if (eiPending) {                         /* EI: snapshot, force exit after next */
         eiPending = 0;
         eiTiming = cyclesRemaining;
         cyclesRemaining = 0;
         inEI = 1;
         continue;
      }
      if (haltHit || cyclesRemaining < 0) {    /* noMoreExec */
         if (inEI) {                           /* checkEI */
            int32_t used = -cyclesRemaining;
            inEI = 0;
            cyclesRemaining = eiTiming - used;
            if (cyclesRemaining < 0) break;
            if (intPending) internal_int();
            continue;
         }
         break;
      }
   }
   {
      int32_t ex = origExec - cyclesRemaining;
      rCounter += ex;
      dwElapsedTicks += ex;
   }
   cyclesRemaining = 0;
   return 0x80000000;
}

UINT32 mz80GetElapsedTicks(UINT32 clear)
{
   UINT32 t = dwElapsedTicks;
   if (clear) dwElapsedTicks = 0;
   return t;
}

void mz80ReleaseTimeslice(void)
{
   origExec -= VIS_REM();
   cyclesRemaining = 0;
}

void mz80init(void)
{
   if (!tablesReady) maketables();
}

void mz80reset(void)
{
   if (!tablesReady) maketables();
   AF.w = 0x0040;                   /* MZ80: Z flag set */
   BC.w = DE.w = HL.w = 0;
   AF2 = BC2 = DE2 = HL2 = 0;
   IX.w = IY.w = 0xffff;
   SP = 0;
   z80pc = 0;
   I = R = 0;
   iff1 = iff2 = 0;
   IM = 0;
   halted = 0;                      /* MZ80 leaves intPending/rCounter */
   eiPending = 0;
   WZ.w = 0;
   z80intAddr = 0x38;
   z80nmiAddr = 0x66;
}

/* ------------------------------------------------------------------ */
/* Context handling                                                    */
/* ------------------------------------------------------------------ */
UINT32 mz80GetContextSize(void)
{
   return sizeof(CONTEXTMZ80);
}

void mz80GetContext(void *p)
{
   CONTEXTMZ80 *c = (CONTEXTMZ80 *)p;
   c->z80Base = z80Base;
   c->z80MemRead = memRead;
   c->z80MemWrite = memWrite;
   c->z80IoRead = ioRead;
   c->z80IoWrite = ioWrite;
   c->z80clockticks = clockticks;   /* MZ80: an unused context field */
   c->z80iff = (iff1 ? 0x01 : 0) | (iff2 ? 0x02 : 0);
   c->z80interruptMode = IM;
   c->z80halted = halted;
   c->z80af.af = AF.w;
   c->z80bc.bc = BC.w;
   c->z80de.de = DE.w;
   c->z80hl.hl = HL.w;
   c->z80afprime = AF2;
   c->z80bcprime = BC2;
   c->z80deprime = DE2;
   c->z80hlprime = HL2;
   c->z80ix.ix = IX.w;
   c->z80iy.iy = IY.w;
   c->z80sp = SP;
   c->z80pc = z80pc;
   c->z80nmiAddr = z80nmiAddr;
   c->z80intAddr = z80intAddr;
   c->z80rCounter = rCounter;
   c->z80i = I;
   c->z80r = R;
   c->z80intPending = intPending;
}

void mz80SetContext(void *p)
{
   CONTEXTMZ80 *c = (CONTEXTMZ80 *)p;
   if (!tablesReady) maketables();
   z80Base = c->z80Base;
   memRead = c->z80MemRead;
   memWrite = c->z80MemWrite;
   ioRead = c->z80IoRead;
   ioWrite = c->z80IoWrite;
   rdPages = getpages(memRead, 0);
   wrPages = getpages(memWrite, 1);
   iff1 = (c->z80iff & 0x01) ? 1 : 0;
   iff2 = (c->z80iff & 0x02) ? 1 : 0;
   IM = (uint8_t)c->z80interruptMode;
   halted = (uint8_t)c->z80halted;
   AF.w = (uint16_t)c->z80af.af;
   BC.w = (uint16_t)c->z80bc.bc;
   DE.w = (uint16_t)c->z80de.de;
   HL.w = (uint16_t)c->z80hl.hl;
   AF2 = (uint16_t)c->z80afprime;
   BC2 = (uint16_t)c->z80bcprime;
   DE2 = (uint16_t)c->z80deprime;
   HL2 = (uint16_t)c->z80hlprime;
   IX.w = (uint16_t)c->z80ix.ix;
   IY.w = (uint16_t)c->z80iy.iy;
   SP = (uint16_t)c->z80sp;
   z80pc = (uint16_t)c->z80pc;
   z80nmiAddr = c->z80nmiAddr;
   z80intAddr = c->z80intAddr;
   rCounter = c->z80rCounter;
   clockticks = c->z80clockticks;
   I = c->z80i;
   R = c->z80r;
   intPending = c->z80intPending;
}

/* ------------------------------------------------------------------ */
/* Register access (debugger helpers)                                  */
/* ------------------------------------------------------------------ */
UINT32 mz80GetRegisterValue(void *p, UINT32 reg)
{
   CONTEXTMZ80 tmp, *c = (CONTEXTMZ80 *)p;
   if (!c) { mz80GetContext(&tmp); c = &tmp; }
   switch (reg) {
   case CPUREG_PC: return c->z80pc;
   case CPUREG_Z80_AF: return c->z80af.af & 0xffff;
   case CPUREG_Z80_BC: return c->z80bc.bc & 0xffff;
   case CPUREG_Z80_DE: return c->z80de.de & 0xffff;
   case CPUREG_Z80_HL: return c->z80hl.hl & 0xffff;
   case CPUREG_Z80_AFPRIME: return c->z80afprime;
   case CPUREG_Z80_BCPRIME: return c->z80bcprime;
   case CPUREG_Z80_DEPRIME: return c->z80deprime;
   case CPUREG_Z80_HLPRIME: return c->z80hlprime;
   case CPUREG_Z80_IX: return c->z80ix.ix & 0xffff;
   case CPUREG_Z80_IY: return c->z80iy.iy & 0xffff;
   case CPUREG_Z80_SP: return c->z80sp;
   case CPUREG_Z80_I: return c->z80i;
   case CPUREG_Z80_R: return c->z80r;
   case CPUREG_Z80_A: return (c->z80af.af >> 8) & 0xff;
   case CPUREG_Z80_B: return (c->z80bc.bc >> 8) & 0xff;
   case CPUREG_Z80_C: return c->z80bc.bc & 0xff;
   case CPUREG_Z80_D: return (c->z80de.de >> 8) & 0xff;
   case CPUREG_Z80_E: return c->z80de.de & 0xff;
   case CPUREG_Z80_H: return (c->z80hl.hl >> 8) & 0xff;
   case CPUREG_Z80_L: return c->z80hl.hl & 0xff;
   case CPUREG_Z80_F: return c->z80af.af & 0xff;
   case CPUREG_Z80_CARRY: return (c->z80af.af & CF) ? 1 : 0;
   case CPUREG_Z80_NEGATIVE: return (c->z80af.af & NF) ? 1 : 0;
   case CPUREG_Z80_PARITY:
   case CPUREG_Z80_OVERFLOW: return (c->z80af.af & PF) ? 1 : 0;
   case CPUREG_Z80_HALFCARRY: return (c->z80af.af & HF) ? 1 : 0;
   case CPUREG_Z80_ZERO: return (c->z80af.af & ZF) ? 1 : 0;
   case CPUREG_Z80_SIGN: return (c->z80af.af & SF) ? 1 : 0;
   case CPUREG_Z80_IFF1: return (c->z80iff & 0x01) ? 1 : 0;
   case CPUREG_Z80_IFF2: return (c->z80iff & 0x02) ? 1 : 0;
   }
   return 0xffffffff;
}

UINT8 mz80SetRegisterValue(void *p, UINT32 reg, UINT32 val)
{
   CONTEXTMZ80 tmp, *c = (CONTEXTMZ80 *)p;
   int live = 0;
   if (!c) { mz80GetContext(&tmp); c = &tmp; live = 1; }
   switch (reg) {
   case CPUREG_PC: c->z80pc = val & 0xffff; break;
   case CPUREG_Z80_AF: c->z80af.af = val & 0xffff; break;
   case CPUREG_Z80_BC: c->z80bc.bc = val & 0xffff; break;
   case CPUREG_Z80_DE: c->z80de.de = val & 0xffff; break;
   case CPUREG_Z80_HL: c->z80hl.hl = val & 0xffff; break;
   case CPUREG_Z80_IX: c->z80ix.ix = val & 0xffff; break;
   case CPUREG_Z80_IY: c->z80iy.iy = val & 0xffff; break;
   case CPUREG_Z80_SP: c->z80sp = val & 0xffff; break;
   case CPUREG_Z80_I: c->z80i = (UINT8)val; break;
   case CPUREG_Z80_R: c->z80r = (UINT8)val; break;
   case CPUREG_Z80_A: c->z80af.af = (c->z80af.af & 0x00ff) | ((val & 0xff) << 8); break;
   default: return 0xff;
   }
   if (live) mz80SetContext(c);
   return 0;
}

UINT32 mz80GetRegisterTextValue(void *p, UINT32 reg, UINT8 *out)
{
   UINT32 v = mz80GetRegisterValue(p, reg);
   static const char hex[] = "0123456789ABCDEF";
   out[0] = hex[(v >> 12) & 15]; out[1] = hex[(v >> 8) & 15];
   out[2] = hex[(v >> 4) & 15];  out[3] = hex[v & 15]; out[4] = 0;
   return 0;
}

UINT8 *mz80GetRegisterName(UINT32 reg)
{
   static UINT8 *names[] = {
      (UINT8 *)"PC", (UINT8 *)"AF", (UINT8 *)"BC", (UINT8 *)"DE", (UINT8 *)"HL",
      (UINT8 *)"AF'", (UINT8 *)"BC'", (UINT8 *)"DE'", (UINT8 *)"HL'",
      (UINT8 *)"IX", (UINT8 *)"IY", (UINT8 *)"SP", (UINT8 *)"I", (UINT8 *)"R",
      (UINT8 *)"A", (UINT8 *)"B", (UINT8 *)"C", (UINT8 *)"D", (UINT8 *)"E",
      (UINT8 *)"H", (UINT8 *)"L", (UINT8 *)"F"
   };
   if (reg < sizeof(names) / sizeof(names[0])) return names[reg];
   return NULL;
}

void mz80WriteValue(UINT8 bWhat, UINT32 dwAddr, UINT32 dwData)
{
   switch (bWhat) {
   case VALUE_BYTE: WM((uint16_t)dwAddr, (uint8_t)dwData); break;
   case VALUE_WORD: WM16((uint16_t)dwAddr, (uint16_t)dwData); break;
   case VALUE_DWORD: WM16((uint16_t)dwAddr, (uint16_t)dwData); WM16((uint16_t)(dwAddr + 2), (uint16_t)(dwData >> 16)); break;
   case VALUE_IO: OUT((uint16_t)dwAddr, (uint8_t)dwData); break;
   }
}

UINT32 mz80ReadValue(UINT8 bWhat, UINT32 dwAddr)
{
   switch (bWhat) {
   case VALUE_BYTE: return RM((uint16_t)dwAddr);
   case VALUE_WORD: return RM16((uint16_t)dwAddr);
   case VALUE_DWORD: return RM16((uint16_t)dwAddr) | ((UINT32)RM16((uint16_t)(dwAddr + 2)) << 16);
   case VALUE_IO: return IN((uint16_t)dwAddr);
   }
   return 0;
}
