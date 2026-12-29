.text
.arm
.global PatchBranch
PatchBranch:
    cmp r0, #5
    blo PatchBranch + 20
    ldrh r0, [r1]
    cmp r0, #8
    bls PatchBranch - 16
