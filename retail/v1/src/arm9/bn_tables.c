/* Precomputed sequences for the three single-word exponents.
 * 三个单字指数对应的预计算序列。 */
const unsigned char Exponent3[12]     = { 0, 8, 1, 1, 1,  1, 1 };
const unsigned char Exponent65537[12] = { 0, 8, 1, 1, 1, 16, 1 };
const unsigned char Exponent17[12]    = { 0, 8, 1, 1, 1,  4, 1 };

const signed char NibbleBits[16] = {
    0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4
};

/* Each window width uses the last 2^width entries.
 * 窗口宽度为 n 时，使用表末尾的 2^n 项。 */
static const unsigned char Shifts[64] = {
    6, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0,
    4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0
};

const unsigned char *WindowShifts[7] = {
    &Shifts[63], &Shifts[62], &Shifts[60], &Shifts[56],
    &Shifts[48], &Shifts[32], &Shifts[0]
};
