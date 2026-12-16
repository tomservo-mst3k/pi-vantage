#ifndef _FIXED_H_
#define _FIXED_H_
#include <stdint.h>
typedef uint32_t fixed;

#define FIX_SHIFT    12

#define FIXED_ZERO   0
#define FIXED_ONE    (1<<FIX_SHIFT)
#define FIXED_TWO    (2<<FIX_SHIFT)
#define FIXED_THREE  (3<<FIX_SHIFT)

#define int2fixed(x) ((x) << FIX_SHIFT)
#define fixed2int(x) ((x) >> FIX_SHIFT)
#define fixed2float(x) (((double)(x)) / (1 << FIX_SHIFT))
#define float2fixed(x) ((fixed) (((double)x) * (1 << FIX_SHIFT)))

/* same results as the original imul/shrd and cdq/shld/idiv inline asm */
static inline fixed fixedmul(fixed m1,fixed m2)
{
   return (fixed)(uint32_t)(((int64_t)(int32_t)m1 * (int32_t)m2) >> FIX_SHIFT);
}
static inline fixed fixeddiv(fixed d1,fixed d2)
{
   return (fixed)(uint32_t)((((int64_t)(int32_t)d1) << FIX_SHIFT) / (int32_t)d2);
}
#endif
