/* game/AlertSlots.cpp - the alert slot table at 0x7792F8 (see AlertSlots.hpp) */
#include "game/PlayerTable.hpp"
#include "s4.h"
#include "game/AlertSlots.hpp"
#include "game/map/HexDistance.hpp"

namespace game {
namespace simulation {

/* the current tick: the dword at +0x20 of the object at 0xA32A04 */
int AlertSlots::CurrentTick()
{
    const uint8_t *object = GAME_VAR(uint8_t *, 0x00A32A04);
    return *reinterpret_cast<const int32_t *>(object + 0x20);
}

/* 0x487F00: an active slot within RANGE of (x, y) (the hex distance of the differences) */
bool AlertSlots::NearActive(const Slot &slot, int x, int y) const
{
    return game::map::HexDistance(x - slot.x, y - slot.y) <= RANGE;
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

    /* the event 0x4F5E80 (cdecl: event, the local player, x, y) is the original code, called at its address */
    using SendFn = int(CC_CDECL *)(int, int, int, int);
    const int player = ::game::PlayerTable::Get().LocalPlayer();
    reinterpret_cast<SendFn>(0x004F5E80)(EVENT_ALERT, player, x, y);
}

}
}

/* hook entry: 0x487F60 (see AlertSlots::Add) */
void CC_THISCALL S4R_AlertSlots_Add(game::simulation::AlertSlots *self, int x, int y)
{
    self->Add(x, y);
    S4R_NO_TAIL_JUMP();
}
