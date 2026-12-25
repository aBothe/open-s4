/* util/SyncRingsDump.cpp - 0x481860 (cdecl, no arguments; ret 0): the sync trace ring at 0x65D588 and the ring at 0x65D58C are
 * each dumped at level 1 (CTraceRing::Dump, thiscall with the ring in ecx, arguments level 1 and unused 0, ret 8).
 * The listing: mov ecx,[0x65D588]; push 0; push 1; call 0x4F0720; mov ecx,[0x65D58C]; push 0; push 1; call 0x4F0720; ret. */
#include "util/CTraceRing.hpp"
#include "util/SyncRingsDump.hpp"

/* hook entry of 0x481860 */
void CC_CDECL S4R_SyncRingsDump_481860()
{
    util::CTraceRing::Instance().Dump(1, 0);
    util::CTraceRing::Evaluation().Dump(1, 0);
    S4R_NO_TAIL_JUMP();
}
