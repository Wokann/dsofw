#ifndef PASSME_IMAGE_H
#define PASSME_IMAGE_H

#include "boot_info.h"

/* Both menu flash and raw Slot-2 images share the final dual-CPU handoff.
 * 菜单闪存与 Slot-2 的 NDS 文件共用双核交接。 */
int ValidNdsImages(const struct CardHeader *header, u32 limit);
int TestNdsHandoff(void);
void CommitNdsImage(const struct CardHeader *header);

#endif
