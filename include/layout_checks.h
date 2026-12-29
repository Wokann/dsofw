#ifndef LAYOUT_CHECKS_H
#define LAYOUT_CHECKS_H

/* C99 compile-time checks. / 在编译期核对硬件及文件布局。 */
#define CHECK_SIZE(type, bytes) \
    typedef char check_size_##type[(sizeof(struct type) == (bytes)) ? 1 : -1]
#define CHECK_OFFSET(type, field, offset) \
    typedef char check_##type##_##field[ \
        ((unsigned long)&((struct type *)0)->field == (offset)) ? 1 : -1]

#endif
