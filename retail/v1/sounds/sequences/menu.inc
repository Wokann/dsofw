BLOCK(seq22,
    TRACK_MASK(0x000E)
    OPEN_TRACK(1, seq22_part2)
    OPEN_TRACK(2, seq22_part4)
    OPEN_TRACK(3, seq22_part5)
    PROGRAM(14)
    PAN(64)
    NOTE(81, 120, 20)
    PAN(0)
)

BLOCK(seq22_part1,
    NOTE(81, 50, 20)
    NOTE(81, 40, 20)
    NOTE(81, 30, 20)
    NOTE(81, 20, 20)
    NOTE(81, 10, 20)
    END()
)

BLOCK(seq22_part2,
    PROGRAM(14)
    PAN(64)
    NOTE(76, 50, 20)
    PAN(0)
)

BLOCK(seq22_part3,
    NOTE(76, 20, 20)
    NOTE(76, 15, 20)
    NOTE(76, 10, 20)
    NOTE(76, 5, 20)
    END()
)

BLOCK(seq22_part4,
    PROGRAM(14)
    PAN(127)
    PITCH_BEND(-2)
    REST(22)
    JUMP(seq22_part1)
)

BLOCK(seq22_part5,
    PROGRAM(14)
    PAN(127)
    PITCH_BEND(-2)
    REST(22)
    JUMP(seq22_part3)
)

BLOCK(seq23,
    TRACK_MASK(0x0002)
    OPEN_TRACK(1, seq23_part2)
    PROGRAM(14)
    PAN(64)
    NOTE(88, 120, 20)
    PAN(127)
)

BLOCK(seq23_part1,
    NOTE(88, 50, 20)
    NOTE(88, 40, 20)
    NOTE(88, 30, 20)
    NOTE(88, 20, 20)
    NOTE(88, 10, 20)
    END()
)

BLOCK(seq23_part2,
    PROGRAM(14)
    PAN(0)
    PITCH_BEND(-2)
    REST(22)
    JUMP(seq23_part1)
)

BLOCK(seq24,
    TRACK_MASK(0x0002)
    OPEN_TRACK(1, seq24_part2)
    PROGRAM(14)
    PAN(64)
    NOTE(88, 120, 20)
    PAN(127)
)

BLOCK(seq24_part1,
    NOTE(88, 50, 20)
    NOTE(88, 30, 20)
    NOTE(88, 10, 20)
    END()
)

BLOCK(seq24_part2,
    PROGRAM(14)
    PAN(0)
    PITCH_BEND(-2)
    REST(22)
    JUMP(seq24_part1)
)

BLOCK(seq25,
    PROGRAM(19)
    NOTE(73, 120, 2)
    REST(6)
    NOTE(72, 120, 2)
    END()
)
