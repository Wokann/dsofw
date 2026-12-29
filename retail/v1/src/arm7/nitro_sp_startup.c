#pragma thumb off

/* The CRT calls this hook before static initializers. / 静态初始化前调用的启动钩子。 */
__declspec(weak) void NitroSpStartUp(void)
{
}
