#ifndef DTCM_H
#define DTCM_H

struct Dtcm {
    unsigned short waitingThreads;
    unsigned char reserved[0x3ff8 - 2];
    volatile unsigned long irqFlags;
};

extern unsigned char DtcmRuntimeStart[];
extern unsigned short IrqWaitQueue;

static inline struct Dtcm *GetDtcm(void)
{
    return (struct Dtcm *)&DtcmRuntimeStart;
}

static inline void SetIrqFlags(unsigned long mask)
{
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    GetDtcm()->irqFlags |= mask;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    struct Dtcm *dtcm = GetDtcm();
    dtcm->irqFlags = dtcm->irqFlags | mask;
#endif
}

#endif
