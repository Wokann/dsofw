.include "src/common/irq_mask.inc"

.text
.arm
DefineIrqControls Arm7EnableIrq,\
                  Arm7DisableIrqReturnPriorMask,\
                  Arm7RestoreIrqReturnPriorMask,\
                  Arm7DisableIrqFiqReturnPriorMasks,\
                  Arm7RestoreIrqFiqMasks,\
                  Arm7ReadProcessorMode
