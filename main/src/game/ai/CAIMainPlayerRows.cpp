/*
 * CAIMainPlayerRows.cpp - the AI manager's pass over its players' slot rows (0x4E6500, cdecl, no arguments, ret 0).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "game/CPlayerManager.hpp"

namespace game::ai {

namespace {
/* the player records: 0x30 bytes each, record i-1 at 0x007D1A08 + 0x30 * (i - 1), the state is the dword at +0
   (the name of the record is not known). The player count is CPlayerManager::NumPlayers(). */
const uintptr_t kPlayerRecords = EXE_ADDRESS(0x007D1A08);
constexpr uintptr_t kRecordSize = 0x30;
constexpr uint32_t kStateA = 2;
constexpr uint32_t kStateB = 3;
/* slot 7 of the AI manager's vtable (0x1C bytes in): PlayerAdded(int player) */
constexpr int kPlayerAddedSlot = 7;
} /* namespace */

/* 0x4E6500 (cdecl, no arguments; ret 0): for players 1..count whose record state is 2 or 3, the AI manager's slot 7
   (PlayerAdded) is called with the player, then the player's slot row is selected: kind 1 when the state is 2, else 2.
   The state is read again after the call, as the original does. */
void CAIMainSelectPlayerRows(void)
{
    const int32_t count = game::CPlayerManager::NumPlayers();
    for (int32_t player = 1; player <= count; ++player) {
        uint32_t *state = reinterpret_cast<uint32_t *>(kPlayerRecords + kRecordSize * static_cast<uintptr_t>(player - 1));
        if (*state != kStateA && *state != kStateB)
            continue;

        CAIMain *const ai = CAIMain::Current();
        void **const vtable = *reinterpret_cast<void ***>(ai);
        reinterpret_cast<void(CC_THISCALL *)(void *, int32_t)>(vtable[kPlayerAddedSlot])(ai, player);

        const uint32_t kind = (*state != kStateA) ? 2u : 1u;
        CAIPlayerSlotTable::SelectRow(player, kind);
    }
}

} /* namespace game::ai */

/* 0x4E6500 (cdecl, no arguments; ret 0): the hook thunk of game::ai::CAIMainSelectPlayerRows */
void CC_CDECL S4R_CAIMain_SelectPlayerRows_4E6500(void)
{
    game::ai::CAIMainSelectPlayerRows();
    S4R_NO_TAIL_JUMP();
}
