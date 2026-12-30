/* game/RecordListRelease.cpp - game::ReleaseFlaggedRecords (0x462CA0, thiscall, no arguments; ret 0). Owner class not named.
   It releases each flagged record (byte +4 nonzero) of the 16-byte record list from +0xB4 to +0xB8 through
   CMapObjectMgr::ReleaseId (0x455550, the global manager), then sets end := begin. The original's compaction loop after the walk
   compares a value with itself, so it never runs; it is not written. The one caller (0x4629BA) is a thiscall on the same object with
   ecx set again after the call, so the value the original leaves in ecx is not read.
   Checked: checkrets 0 mismatches; romans1 identical (6 of 6, hook on against off); random-map runs through. Verified by reading the
   disassembly and the gates; the caller path may not run in romans1. */
#include "game/objects/CCart.hpp"
#include "msvc6.h"
#include "game/RecordListRelease.hpp"
#include "game/simulation/CMapObjectMgr.hpp"

namespace game {

/* 0x462CA0 (thiscall, no arguments; ret 0) */
void ReleaseFlaggedRecords(void *self)
{
    game::simulation::CCart *cart = static_cast<game::simulation::CCart *>(self);

    for (uint32_t i = 0;; ++i) {
        game::garrison::CGarrisonSlot *begin = cart->garrisonSlots.first;
        if (!begin)
            break;
        game::garrison::CGarrisonSlot *end = cart->garrisonSlots.last;
        int32_t count = static_cast<int32_t>(end - begin); /* sar: the records between begin and end */
        if (i >= (uint32_t)count)
            break;

        const game::garrison::CGarrisonSlot &slot = begin[i];
        if (slot.isLocked != 0) {
            /* CMapObjectMgr::ReleaseId (0x455550): the manager is the global one, the ecx of the call is not used */
            game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(slot.objectId));
        }
    }

    /* end := begin (the list is emptied) */
    cart->garrisonSlots.last = cart->garrisonSlots.first;
}

}

void CC_THISCALL S4R_ReleaseFlaggedRecords(void *self)
{
    game::ReleaseFlaggedRecords(self);
}
