/**
 * @file CursorEntryTails_Sweep10.cpp
 * @brief Sweep 10 entries: 18 original functions of the game::ai cursor code (CKindHeadCursor, CPlayerKindCursor,
 *        CBuildingKindCursor) that are not rebuilt yet. Their owner is not known: the entries are free functions in the global
 *        namespace (declared in CursorEntryTails_Sweep10.hpp). The original's named entries (0x50BD50, 0x50BD90, 0x50C1A0 and
 *        others) stay hooks of their own; the callees are called by their original address, which reaches the hook.
 *        Field offsets are on the object (this) as bytes; the entry table at 0x738A4C holds entry pointers indexed by id.
 */
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/ai/CursorEntryTails_Sweep10.hpp"
#include "game/ai/CPlayerKindCursor.hpp"
#include "game/ai/CKindHeadCursor.hpp"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/ai/CKindHeadCursor.hpp"
#include "game/ai/CPlayerKindCursor.hpp"
#include "game/ai/CAIAreaTable.hpp"
#include "game/objects/ObjectBase.hpp"

namespace {

/* The table of entry pointers (indexed by an id) and the flag mask the original tests in an entry's dword at +0x14.
   The meaning of the mask is not known; the name only says which test it is. */
constexpr uint32_t kEntryFlags3000000 = 0x03000000;

/* The cursors behind the untyped self of these entries. */
game::ai::CPlayerKindCursor &PlayerCursor(void *self) { return *static_cast<game::ai::CPlayerKindCursor *>(self); }
game::ai::CKindHeadCursor &HeadCursor(void *self) { return *static_cast<game::ai::CKindHeadCursor *>(self); }
game::ai::CBuildingKindCursor &BuildingCursor(void *self) { return *static_cast<game::ai::CBuildingKindCursor *>(self); }

bool EntryHasFlags(int32_t id, uint32_t mask)
{
    return (static_cast<uint32_t>(game::simulation::CObjectList::Instance()[static_cast<uint32_t>(id)]->flags) & mask) != 0;
}

/* Calls a thiscall entry (ret 0) by its original address with the object in ecx; the result is the callee's eax. */
int32_t CallThiscallEntry(uintptr_t targetAddress, void *self)
{
    return reinterpret_cast<int32_t(CC_THISCALL *)(void *)>(targetAddress)(self);
}

/* Shared body of the entries that read the id in found: when the id is not 0 and its entry has no 0x3000000 flag, the
   original jumps to targetAddress; otherwise it returns the id (0 or the flagged id). */
int32_t TailWhenEntryNotFlagged(void *self, const uint32_t &found, uintptr_t targetAddress)
{
    const int32_t id = static_cast<int32_t>(found);
    if (id != 0 && !EntryHasFlags(id, kEntryFlags3000000)) {
        return CallThiscallEntry(targetAddress, self);
    }
    return id;
}

/* Shared body of the entries that read the found id at +0x18 and jump on it: a nonzero id jumps to nonZeroTarget, a zero id to
   zeroTarget. */
int32_t TailByFieldNonZero(void *self, const uint32_t &found, uintptr_t nonZeroTarget, uintptr_t zeroTarget)
{
    const int32_t id = static_cast<int32_t>(found);
    return CallThiscallEntry(id != 0 ? nonZeroTarget : zeroTarget, self);
}

/* Shared body of the three-argument setups (ret 0xC): the first argument goes to +0x8, the second to +0xC, the third (or the
   second when the third is 0) to +0x10. Counter and found are cleared. Returns the value stored at +0x10 (the original's eax). */
int32_t InitRangeCursor(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument)
{
    const int32_t last = thirdArgument != 0 ? thirdArgument : secondArgument;
    game::ai::CPlayerKindCursor &cursor = PlayerCursor(self);
    cursor.kind = 0;
    cursor.found = 0;
    cursor.player = static_cast<uint32_t>(firstArgument);
    cursor.startKind = static_cast<uint32_t>(secondArgument);
    cursor.kindLimit = last;
    return last;
}

} /* namespace */

/* 0x50AC30 (thiscall, no arguments; ret 0; returns 0): clears the 0x90 dwords of the area table's block (+0xC4). */
int32_t CC_THISCALL S4R_ClearDwordBlock_50AC30(void *self)
{
    game::ai::CAIAreaTable *table = static_cast<game::ai::CAIAreaTable *>(self);
    __builtin_memset(table->block, 0, sizeof table->block);
    return 0;
}

/* 0x50BC50 (thiscall, three stack arguments; ret 0xC; returns the value stored at +0x10): range setup, see InitRangeCursor. */
int32_t CC_THISCALL S4R_InitRangeCursor_50BC50(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument)
{
    return InitRangeCursor(self, firstArgument, secondArgument, thirdArgument);
}

/* 0x50BF20 (thiscall, three stack arguments; ret 0xC): same instructions as 0x50BC50. */
int32_t CC_THISCALL S4R_InitRangeCursor_50BF20(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument)
{
    return InitRangeCursor(self, firstArgument, secondArgument, thirdArgument);
}

/* 0x50C1F0 (thiscall, three stack arguments; ret 0xC): same instructions as 0x50BC50. */
int32_t CC_THISCALL S4R_InitRangeCursor_50C1F0(void *self, int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument)
{
    return InitRangeCursor(self, firstArgument, secondArgument, thirdArgument);
}

/* 0x50BD30 (thiscall, no arguments; ret 0): id at +0x4; if nonzero and not flagged 0x3000000, jumps to 0x50BCD0; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BD30(void *self)
{
    return TailWhenEntryNotFlagged(self, PlayerCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CPlayerKindCursor_NextSettler) /* 0x50BCD0 */);
}

/* 0x50BE50 (thiscall, no arguments; ret 0): id at +0x18; if nonzero and not flagged 0x3000000, jumps to 0x50BDD0; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BE50(void *self)
{
    return TailWhenEntryNotFlagged(self, HeadCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_NextSettler) /* 0x50BDD0 */);
}

/* 0x50BF00 (thiscall, no arguments; ret 0): id at +0x4; if nonzero and not flagged 0x3000000, jumps to 0x50BED0; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50BF00(void *self)
{
    return TailWhenEntryNotFlagged(self, PlayerCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CPlayerKindCursor_SeekCountedAfterFound) /* 0x50BED0 */);
}

/* 0x50C000 (thiscall, no arguments; ret 0): id at +0x4; if nonzero and not flagged 0x3000000, jumps to 0x50BFA0; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C000(void *self)
{
    return TailWhenEntryNotFlagged(self, PlayerCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CPlayerKindCursor_NextWordHead) /* 0x50BFA0 */);
}

/* 0x50C120 (thiscall, no arguments; ret 0): id at +0x18; if nonzero and not flagged 0x3000000, jumps to 0x50C0A0; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C120(void *self)
{
    return TailWhenEntryNotFlagged(self, HeadCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_NextWordHead) /* 0x50C0A0 */);
}

/* 0x50C2D0 (thiscall, no arguments; ret 0): id at +0x4; if nonzero and not flagged 0x3000000, jumps to 0x50C270; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C2D0(void *self)
{
    return TailWhenEntryNotFlagged(self, PlayerCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CPlayerKindCursor_NextBuilding) /* 0x50C270 */);
}

/* 0x50C3F0 (thiscall, no arguments; ret 0): id at +0x18; if nonzero and not flagged 0x3000000, jumps to 0x50C370; else returns id. */
int32_t CC_THISCALL S4R_TailWhenEntryNotFlagged_50C3F0(void *self)
{
    return TailWhenEntryNotFlagged(self, BuildingCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CBuildingKindCursor_Next) /* 0x50C370 */);
}

/* 0x50BE70 (thiscall, no arguments; ret 0): id at +0x18; nonzero jumps to 0x50BDD0, zero jumps to 0x50BD90. */
int32_t CC_THISCALL S4R_TailByFieldNonZero_50BE70(void *self)
{
    const int32_t result = TailByFieldNonZero(self, HeadCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_NextSettler) /* 0x50BDD0 */, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_BeginSettler) /* 0x50BD90 */);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50C140 (thiscall, no arguments; ret 0): id at +0x18; nonzero jumps to 0x50C0A0, zero jumps to 0x50C060. */
int32_t CC_THISCALL S4R_TailByFieldNonZero_50C140(void *self)
{
    const int32_t result = TailByFieldNonZero(self, HeadCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_NextWordHead) /* 0x50C0A0 */, reinterpret_cast<uintptr_t>(&S4R_CKindHeadCursor_BeginWordHead) /* 0x50C060 */);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50C410 (thiscall, no arguments; ret 0): id at +0x18; nonzero jumps to 0x50C370, zero jumps to 0x50C330. */
int32_t CC_THISCALL S4R_TailByFieldNonZero_50C410(void *self)
{
    const int32_t result = TailByFieldNonZero(self, BuildingCursor(self).found, reinterpret_cast<uintptr_t>(&S4R_CBuildingKindCursor_Next) /* 0x50C370 */, reinterpret_cast<uintptr_t>(&S4R_CBuildingKindCursor_Begin) /* 0x50C330 */);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50BE90 (thiscall, two stack arguments; ret 8; returns the second argument): +0x0 = second, +0x4 = 0, +0x8 = first. */
int32_t CC_THISCALL S4R_StoreSecondAndZeroFirst_50BE90(void *self, int32_t firstArgument, int32_t secondArgument)
{
    game::ai::CPlayerKindCursor &cursor = PlayerCursor(self);
    cursor.kind = static_cast<uint32_t>(secondArgument);
    cursor.found = 0;
    cursor.player = static_cast<uint32_t>(firstArgument);
    return secondArgument;
}

/* 0x50C160 (thiscall, two stack arguments; ret 8; returns the second argument): same instructions as 0x50BE90. */
int32_t CC_THISCALL S4R_StoreSecondAndZeroFirst_50C160(void *self, int32_t firstArgument, int32_t secondArgument)
{
    game::ai::CPlayerKindCursor &cursor = PlayerCursor(self);
    cursor.kind = static_cast<uint32_t>(secondArgument);
    cursor.found = 0;
    cursor.player = static_cast<uint32_t>(firstArgument);
    return secondArgument;
}

/* 0x50C180 (thiscall, no arguments; ret 0; returns the result of 0x50C1D0): the object at +0x4 is
   CBuildingLists::FirstObject(player = +0x8, kind = +0x0) on the building lists at 0x6E4F80; then 0x50C1D0 (SeekFound of
   the same cursor) runs and its eax is returned. The names of the two arguments are guesses. */
int32_t CC_THISCALL S4R_FirstObjectThenSeekFound_50C180(void *self)
{
    const int32_t object = S4R_CBuildingLists_FirstObject( /* 0x426020 */
        &game::buildings::CBuildingLists::Instance(), static_cast<int32_t>(PlayerCursor(self).player), static_cast<int32_t>(PlayerCursor(self).kind));
    PlayerCursor(self).found = static_cast<uint32_t>(object);
    const int32_t result = CallThiscallEntry(reinterpret_cast<uintptr_t>(&S4R_CPlayerKindCursor_SeekFound) /* 0x50C1D0 */, self);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50C700 (thiscall, two stack arguments; ret 8; returns the result of 0x508AD0): calls the cdecl 0x508AD0 with
   (+0xC, first, second); the caller pops the three arguments. */
int32_t CC_THISCALL S4R_CallCdeclWithField0xC_50C700(void *self, int32_t firstArgument, int32_t secondArgument)
{
    return static_cast<int32_t>(S4R_CBuildingLists_CountFor( /* 0x508AD0 */
        static_cast<uint32_t>(BuildingCursor(self).index), static_cast<uint32_t>(firstArgument), static_cast<uint32_t>(secondArgument)));
}
