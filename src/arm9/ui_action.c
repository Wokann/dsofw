#include "ui_flags.h"

/* A nonzero result completes this UI state. / 返回非零值，结束当前界面状态。 */
int FinishUiState(void)
{
    SetUiFlag0();
    return 1;
}
