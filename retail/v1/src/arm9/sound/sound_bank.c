#include "arm9/cache.h"
#include "sound_bank.h"

/* An archive chains the bank slots that use it. / 波形库串联所有引用它的音色库槽位。 */
void AssignWaveArchive(struct SoundBank *bank, int slot, struct WaveArchive *archive)
{
    /* Every occupied slot is already linked into its archive.
     * 已绑定的槽位一定在原波形库的引用链上。 */
    if (bank->waves[slot].archive) {
        struct WaveLink *p;

        if (archive == bank->waves[slot].archive)
            return;
        p = bank->waves[slot].archive->links;
        if (&bank->waves[slot] == p) {
            bank->waves[slot].archive->links = bank->waves[slot].next;
            CleanDataCacheRange(bank->waves[slot].archive, sizeof(*archive));
        } else {
            while (p) {
                if (&bank->waves[slot] == p->next)
                    break;
                p = p->next;
            }
            p->next = bank->waves[slot].next;
            CleanDataCacheRange(p, sizeof(*p));
        }
    }
    struct WaveLink *head = archive->links;
    archive->links = &bank->waves[slot];
    bank->waves[slot].next = head;
    bank->waves[slot].archive = archive;
    CleanDataCacheRange(bank, sizeof(*bank));
    CleanDataCacheRange(archive, sizeof(*archive));
}
