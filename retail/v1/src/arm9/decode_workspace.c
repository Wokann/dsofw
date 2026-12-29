/* Space before the decoder tables. / 解压表前的预留空间。 */
#if FW_REGION == INTL
    unsigned char ResourceWorkSpace[32];
#endif

#if (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    /* Two interleaved streams, followed by the tree stack and child tables.
     * 两路交错的数据流状态，后接建树栈和子节点表。
     * MWLD places equal-sized arrays in reverse order. / 同尺寸数组按声明的逆序排放。 */
    unsigned int P345DecodeWorkspace[8][2];
    unsigned short P345TreeStack[256];
    #if FW_REGION == INTL
        unsigned int P345LengthZeroChildren[1024];
        unsigned int P345LengthOneChildren[1024];
    #elif FW_REGION == IQUE || FW_REGION == KOR
        unsigned int P345LengthOneChildren[1024];
        unsigned int P345LengthZeroChildren[1024];
    #endif
    unsigned int P345DistanceOneChildren[4096];
    unsigned int P345DistanceZeroChildren[4096];
#endif
