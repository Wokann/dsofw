typedef void (*Initializer)(void);
extern Initializer const Initializers[];

static int RuntimeWord;
static int RuntimeState[6];

int *GetRuntimeState(void)
{
    return RuntimeState;
}

int *GetRuntimeWord(void)
{
    return &RuntimeWord;
}

void RunInitializers(void)
{
    Initializer const *p = Initializers;

    while (p && *p) {
        (*p)();
        p++;
    }
}

void *ZeroBytes(void *ptr, unsigned size)
{
    unsigned char *p = ptr;

    if (ptr && size) {
        do {
            *p++ = 0;
        } while (--size);
    }
    return ptr;
}

/* Both CPUs place the same two words after their initializer entry.
 * 两个 CPU 的初始化入口后都有这两个相同的字段。 */
const struct {
    Initializer run;
    unsigned long words[2];
} Arm9InitRecord = { RunInitializers, { 0x21, 0x100180 } };
