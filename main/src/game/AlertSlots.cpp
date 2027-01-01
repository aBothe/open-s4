/* game/AlertSlots.cpp - game::AlertSlots (see AlertSlots.hpp): the 15 alert slots at 0x7792F8, 16 bytes each (used, x, y,
   expiry tick). The name is a guess from the use.
   `Add` (0x487F60, thiscall, two arguments x, y; ret 8): when no active slot lies within hex distance 25, the first unused or expired
   slot takes the position for 0x1A4 ticks and the event 0x992 is sent to the local player through 0x4F5E80, which is not rebuilt and is
   called at its original address (the boundary). Its caller is slot 6 of CTowerSoldier, which is not rebuilt.
   Checked: checkrets 0 mismatches; romans1 identical; random-map runs through. Not logged in a test run. */
#include "game/CPlayerManager.hpp"
#include "msvc6.h"
#include "game/CTextMsgHandler.hpp"
#include "game/AlertSlots.hpp"
#include "game/CGameClock.hpp"
#include "game/map/HexDistance.hpp"

namespace game {

/* the current tick: the game clock (the dword at +0x20 of the object at 0xA32A04) */
int AlertSlots::CurrentTick()
{
    return CGameClock::Instance().GetTick();
}

/* 0x487F00: an active slot within RANGE of (x, y) (the hex distance of the differences) */
bool AlertSlots::NearActive(const Slot &slot, int x, int y) const
{
    return game::map::HexDistance(x - slot.x, y - slot.y) <= RANGE;
}

/* 0x487F30 (thiscall on the slot; three stack arguments: tick, x, y; ret 0xC). See the header. */
bool AlertSlots::Slot::Fill(int tick, int x, int y)
{
    if (used != 0)
        return false;
    used = 1;
    expiry = tick + LIFETIME;
    this->x = x;
    this->y = y;
    return true;
}

/* 0x487F60 (thiscall on the table; ret 8). See the header. The free index is the first slot that is unused or expired
   (a slot found expired is marked unused as it is scanned). An active slot within range returns without a change apart
   from the expired slots already cleared. */
void AlertSlots::Add(int x, int y)
{
    Slot *slots = reinterpret_cast<Slot *>(this);
    const int tick = CurrentTick();
    int freeIndex = SLOT_COUNT;
    for (int i = 0; i < SLOT_COUNT; ++i) {
        Slot &slot = slots[i];
        if (slot.used == 0) {
            if (freeIndex == SLOT_COUNT)
                freeIndex = i;
            continue;
        }
        if (tick > slot.expiry) {
            slot.used = 0;
            if (freeIndex == SLOT_COUNT)
                freeIndex = i;
            continue;
        }
        if (NearActive(slot, x, y))
            return;
    }
    if (freeIndex == SLOT_COUNT)
        return;

    Slot &slot = slots[freeIndex];
    slot.used = 1;
    slot.expiry = tick + LIFETIME;
    slot.x = x;
    slot.y = y;

    const int player = ::game::CPlayerManager::LocalPlayer();
    ::game::CTextMsgHandler::ShowMessageAt(EVENT_ALERT, player, x, y);
}

}

/* hook entry: 0x487F60 (see AlertSlots::Add) */
void CC_THISCALL S4R_AlertSlots_Add(game::AlertSlots *self, int x, int y)
{
    self->Add(x, y);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x487F00 (AlertSlots::NearActive; thiscall on the slot, two stack arguments x and y; ret 8). The method is
   private, so the thunk makes the same test itself: the hex distance of the differences is at most RANGE. */
bool CC_THISCALL S4R_AlertSlots_NearActive(const game::AlertSlots::Slot *self, int x, int y)
{
    const bool isNear = game::map::HexDistance(x - self->x, y - self->y) <= game::AlertSlots::RANGE;
    S4R_NO_TAIL_JUMP();
    return isNear;
}

/* hook entry: 0x487F30 (see AlertSlots::Slot::Fill) */
bool CC_THISCALL S4R_AlertSlots_SlotFill(game::AlertSlots::Slot *self, int tick, int x, int y)
{
    const bool taken = self->Fill(tick, x, y);
    S4R_NO_TAIL_JUMP();
    return taken;
}
