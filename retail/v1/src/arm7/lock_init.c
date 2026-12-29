static int LockIdInitialized;
void InitBusOwner(void);

void Arm7InitLockId(void)
{
    if (!LockIdInitialized) {
        LockIdInitialized = 1;
        InitBusOwner();
    }
}
