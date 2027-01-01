/* game/objects/CFerryShip_RemoveEntryMatching.cpp - CFerryShip::RemoveEntryMatching (0x466D70), a member of CFerryShip (see CFerryShip.hpp).
   The entries are the msvc6::Vector at +0xB0 (first +0xB4, last +0xB8) of 24-byte FerryEntry records; the key is the dword at +0xC.
   Not called by any caller found in the exe (no direct call, no vtable slot), so the eax left by the original is not reproduced: the port is
   void, and the hook thunk returns nothing. */
#include "msvc6.h"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/FerryEntry.hpp"

/* 0x466D70 (thiscall, one stack argument: a pointer to an entry whose objectId is the key; ret 4). The name is a guess.
   The walk starts at first. An empty list ends it (the count last - first is tested before every entry, but neither changes), as
   does current at or above last (unsigned). Bug of the original fixed: it also compared the slot at last, one past the end,
   and a stale copy there with the key made the shift loop run past the end. The first entry with the key is removed:
   the later entries move down one slot and last goes down by one entry. The key is read from the pattern each time in the original;
   no step writes the pattern before the removal, so reading it once is the same. */
void game::simulation::CFerryShip::RemoveEntryMatching(const FerryEntry *pattern)
{
    FerryEntry *current = entries.first;
    if (current == nullptr)
        return;
    for (;;) {
        if (entries.last - entries.first == 0)
            return;
        if (reinterpret_cast<uintptr_t>(current) >= reinterpret_cast<uintptr_t>(entries.last))
            return;
        if (current->objectId == pattern->objectId)
            break;
        ++current;
    }

    FerryEntry *const end = entries.last;
    for (FerryEntry *source = current + 1; source != end; ++source)
        *(source - 1) = *source;
    entries.last = end - 1;
}

/* hook entry of 0x466D70: thiscall, one stack argument (ret 4) */
void CC_THISCALL S4R_CFerryShip_RemoveEntryMatching(game::simulation::CFerryShip *self, const game::simulation::FerryEntry *pattern)
{
    self->RemoveEntryMatching(pattern);
    S4R_NO_TAIL_JUMP();
}
