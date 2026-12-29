.text
.arm
.global PatchInstructions
PatchInstructions:
    cmp r0, #5
    bxlo lr
    ldrh r0, [r1]
    cmp r0, #8
    bls PatchInstructions - 16
