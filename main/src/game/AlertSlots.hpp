/* game/AlertSlots.hpp - a table of 15 alert slots at 0x7792F8 (the name is a guess from the use: a position is added, it stays
   for 0x1A4 ticks, and a new alert is announced with the event 0x992 to the local player).

   Each slot is 16 bytes: used (byte, +0), x (+4), y (+8), expiry tick (+0xC). */
#ifndef S4R_GAME_ALERTSLOTS_HPP
#define S4R_GAME_ALERTSLOTS_HPP

#include "msvc6.h"

namespace game {

class AlertSlots {
public:
    struct Slot {
        uint8_t used;     /* +0 */
        uint8_t pad[3];   /* +1 */
        int32_t x;        /* +4 */
        int32_t y;        /* +8 */
        int32_t expiry;   /* +0xC: the tick after which the slot is free */

        /* 0x487F30 (thiscall on the slot, three stack arguments: the tick, x, y; ret 0xC): when the slot is free (used 0), it takes
           the position: used 1, x, y, and expiry = tick + LIFETIME (0x1A4). Returns true when it was taken, false when the slot
           was in use. The original AlertSlots::Add (0x487F60) calls it at its end; the rebuilt Add does the same steps inline. */
        bool Fill(int tick, int x, int y);
    };
    static_assert(sizeof(Slot) == 0x10, "AlertSlots::Slot is 16 bytes");

    static const int SLOT_COUNT = 15;
    static const int LIFETIME = 0x1A4;   /* ticks */
    static const int RANGE = 25;         /* hex distance within which an active slot blocks a new one */
    static const int EVENT_ALERT = 0x992;

    /* 0x487F60 (thiscall on the table at 0x7792F8; two stack arguments x, y; ret 8): when no active slot lies within
       RANGE of (x, y), the first free slot takes the position and the alert is sent. An expired slot is freed while the
       table is scanned, so the scan changes the table even when it returns early. Sending: 0x4F5E80 (cdecl: event,
       player, x, y), not rebuilt, called at its original address. */
    void Add(int x, int y);

    /* the table of the 15 slots at 0x7792F8 (one object, not a pointer: the game constructs it there) */
    static AlertSlots &Instance() { alignas(4) static uint8_t storage[SLOT_COUNT * 0x10]{}; return reinterpret_cast<AlertSlots &>(storage); }

private:
    static int CurrentTick();
    bool NearActive(const Slot &slot, int x, int y) const;
};

}

/* hook entry: thiscall, two stack arguments (ret 8) */
void CC_THISCALL S4R_AlertSlots_Add(game::AlertSlots *self, int x, int y);
/* hook entry of AlertSlots::Slot::Fill (0x487F30): thiscall on the slot, three stack arguments (ret 0xC) */
bool CC_THISCALL S4R_AlertSlots_SlotFill(game::AlertSlots::Slot *self, int tick, int x, int y);
/* hook entry of 0x487F00 (AlertSlots::NearActive): thiscall on the slot, two stack arguments x and y (ret 8) */
bool CC_THISCALL S4R_AlertSlots_NearActive(const game::AlertSlots::Slot *self, int x, int y);

#endif
