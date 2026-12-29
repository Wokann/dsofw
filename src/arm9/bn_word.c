#include "bignum.h"

int BN_add_word(BIGNUM *a, u32 word)
{
    int i;

    if (!word)
        return 1;
    if (a->neg) {
        if (a->top > 1) {
            int result;

            a->neg = 0;
            result = BN_sub_word(a, word);
            a->neg = 1;
            return result;
        }
        u32 low = a->d[0];
        if (low > word) {
            a->d[0] = low - word;
        } else if (low < word) {
            a->neg = 0;
            a->d[0] = word - low;
        } else {
            a->neg = 0;
            a->top = 0;
        }
        return 1;
    }

    if (!bn_wexpand(a, a->top + 1))
        return 0;
    /* Reserve a zero word for a final carry. / 为最高位进位留一个零字。 */
    a->d[a->top] = 0;
    for (i = 0;; i++) {
        u32 sum = word + a->d[i];
        a->d[i] = sum;
        if (word <= sum)
            break;
        word = 1;
    }
    if (i >= a->top)
        a->top++;
    return 1;
}

int BN_sub_word(BIGNUM *a, u32 word)
{
    int i;

    if (!word)
        return 1;
    if (a->neg) {
        a->neg = 0;
        i = BN_add_word(a, word);
        a->neg = 1;
        return i;
    }
    if (a->top <= 1) {
        if (!a->top) {
            if (!bn_wexpand(a, 1))
                return 0;
            a->d[0] = word;
            a->neg = 1;
            a->top = 1;
            return 1;
        }
        u32 low = a->d[0];
        if (low == word) {
            a->top = 0;
        } else if (low > word) {
            a->d[0] = low - word;
        } else {
            a->neg = 1;
            a->d[0] = word - low;
        }
        return 1;
    }

    /* Propagate the borrow to the first nonzero higher word.
     * 逐字传递借位，直到高位有足够的值可减。 */
    i = 0;
    for (;;) {
        if (a->d[i] >= word) {
            a->d[i] -= word;
            break;
        }
        a->d[i] -= word;
        i++;
        word = 1;
    }
    if (!a->d[i] && i == a->top - 1)
        a->top--;
    return 1;
}
