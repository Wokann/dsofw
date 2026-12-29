#include "pxi_fifo.h"
#include "sound_commands.h"


static void ReceiveSoundCommands(u32 tag, u32 data, int error)
{
    u32 mask = Arm7DisableIrq();

    /* ARM9 sends a request list or zero to wake the thread.
     * ARM9 发送命令链表地址，发送零时只唤醒声音线程。 */
    if (data >= 0x02000000)
        Arm7SendMessage(&SoundCommands.queue, (void *)data, 0);
    else if (!data)
        PostSoundCommand();
    Arm7RestoreIrq(mask);
}

void RegisterSoundCallback(void)
{
    Arm7SetPxiReceiveCallback(7, ReceiveSoundCommands);
}
