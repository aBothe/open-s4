/* game/roles/buildings/CDarkTempleRole_Construct.cpp - CDarkTempleRole::Construct, the original 0x42E7D0: the constructor of a new
   dark temple (thiscall, no arguments; ret 0; returns this).
   The original calls the base constructor (0x428D10, S4R_RoleBaseConstruct428D10), stores the mode byte at +0x1A4 (the uninitialised
   local of the original; stored as 0 here, as in ConstructForLoad, and never read), clears the vector pointers at +0x1A8, +0x1AC and
   +0x1B0, and stores the vptr 0x5C540C. Then, once per process (the flag byte at 0x72C344), it sets the flag, zeroes the 67 bytes of the
   index table at 0x72C2E4 and the six dwords of the entry table at 0x72C32C, and for each of the six keys of 0x5C53F0 that is above 0:
   the byte at 0x72C2E4 + key gets the index, and the AI manager's virtual slot 13 (0x34) with the key gives the entry at the index.
   The unwind action is IBuildingRole::SetVtableOnly, as in ConstructForLoad (the original's exception frame 0x5B2916 is not rebuilt). */
#include "s4.h"
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ai/CAIMain.hpp"

namespace {

/* the once-only flag of the tables (0x72C344), the index table (67 bytes at 0x72C2E4), the entry table (six dwords at 0x72C32C) and
   the six keys (six signed dwords at 0x5C53F0) */
constexpr uintptr_t kTablesInitFlag = 0x0072C344u;
constexpr uintptr_t kIndexTable = 0x0072C2E4u;
constexpr uint32_t kIndexTableBytes = 67;
constexpr uintptr_t kEntryTable = 0x0072C32Cu;
constexpr uintptr_t kKeyTable = 0x005C53F0u;
constexpr int32_t kKeyCount = 6;

/* the one-time fill of the index and entry tables (the body after the flag test of the original) */
void FillDarkTempleTables()
{
    *reinterpret_cast<uint8_t *>(kTablesInitFlag) = 1;

    uint8_t *const indexTable = reinterpret_cast<uint8_t *>(kIndexTable);
    for (uint32_t i = 0; i < kIndexTableBytes; ++i)
        indexTable[i] = 0;

    void **const entryTable = reinterpret_cast<void **>(kEntryTable);
    for (int32_t i = 0; i < kKeyCount; ++i)
        entryTable[i] = nullptr;

    for (int32_t i = 0; i < kKeyCount; ++i) {
        const int32_t key = reinterpret_cast<const int32_t *>(kKeyTable)[i];
        if (key > 0) {
            indexTable[key] = static_cast<uint8_t>(i);
            game::ai::CAIMain *const ai = game::ai::CAIMain::Current();
            void *const entry = reinterpret_cast<void *(CC_THISCALL *)(void *, int32_t)>(VFUNC(ai, 13))(ai, key);
            entryTable[i] = entry;
        }
    }
}

} /* namespace */

namespace game::roles::buildings {

/* 0x42E7D0 (thiscall, no arguments; ret 0; returns this): see the file header */
CDarkTempleRole *CDarkTempleRole::Construct()
{
    S4R_RoleBaseConstruct428D10(this);

    msvc6::UnwindGuard onBase([this] { IBuildingRole::SetVtableOnly(); });
    mode = 0; /* the original stores an uninitialised local byte here; it is never read */
    itemsBegin = nullptr;
    itemsEnd = nullptr;
    itemsCap = nullptr;
    *reinterpret_cast<uintptr_t *>(this) = 0x005C540Cu;

    if (*reinterpret_cast<uint8_t *>(kTablesInitFlag) == 0)
        FillDarkTempleTables();
    onBase.Dismiss();
    return this;
}

} /* namespace game::roles::buildings */

/* 0x42E7D0 (thiscall, no arguments; ret 0; returns this): the hook thunk of CDarkTempleRole::Construct */
game::roles::buildings::CDarkTempleRole *CC_THISCALL S4R_CDarkTempleRole_Construct(game::roles::buildings::CDarkTempleRole *self)
{
    game::roles::buildings::CDarkTempleRole *const result = self->Construct();
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return result;
}
