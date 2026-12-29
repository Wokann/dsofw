#ifndef HARDWARE_MATH_H
#define HARDWARE_MATH_H

#include "types.h"

#define REG_DIVCNT          (*(vu16 *)0x04000280)
#define REG_DIV_NUMER_L     (*(vu32 *)0x04000290)
#define REG_DIV_NUMER       (*(vu64 *)0x04000290)
#define REG_DIV_NUMER_S     (*(volatile s64 *)0x04000290)
#define REG_DIV_DENOM       (*(vu64 *)0x04000298)
#define REG_DIV_DENOM_S     (*(volatile s64 *)0x04000298)
#define REG_DIV_RESULT_S    (*(volatile s64 *)0x040002A0)
#define REG_DIV_RESULT_L    (*(volatile int *)0x040002A0)
#define REG_SQRTCNT         (*(vu16 *)0x040002B0)
#define REG_SQRT_RESULT     (*(vu32 *)0x040002B4)
#define REG_SQRT_PARAM_L    (*(vu32 *)0x040002B8)
#define REG_SQRT_PARAM      (*(vu64 *)0x040002B8)

#endif
