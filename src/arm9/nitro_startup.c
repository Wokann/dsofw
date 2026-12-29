#pragma thumb off

/* The CRT calls this hook before static initializers. / 静态初始化前调用的启动钩子。 */
__declspec(weak) void NitroStartUp(void)
{
}

/* The constructor list ends at the first null. / 空指针标记构造函数表末尾。 */
typedef void (*Initializer)(void);
Initializer const Initializers[] = { 0 };
