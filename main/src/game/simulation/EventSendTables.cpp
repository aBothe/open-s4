/*
 * EventSendTables.cpp - SendTableEvent (0x4B4D50): two row tables (0x5D78B0 and 0x5D78C4, one row pointer per a) are read at
 * b + 2; when the first value is in 1..0x55 or 0x65..0x73, the event sender of CLogic gets seven arguments (slot 4).
 */
#include "msvc6.h"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/EventSendTables.hpp"

namespace game::simulation {

/* the two tables: a dword per a at 0x5D78B0 and at 0x5D78C4, each a pointer to a row of dwords (the names are not known) */
static inline const uint32_t kRowTableAAddress = EXE_ADDRESS(0x005D78B0u);
static inline const uint32_t kRowTableBAddress = EXE_ADDRESS(0x005D78C4u);
/* the sender's virtual slot 4 (0x10 / 4) */
#define EVENT_SENDER_SLOT_4 0x10u

/* the sender's slot 4: seven stack arguments, the object as this (ret 0x1C) */
typedef void (CC_THISCALL *EventSenderSlot4Fn)(void *, int, int, int, int, int, int, int);

/* the row of a dword table at `tableAddr` for the index a (a pointer per a, read as the original's [a * 4 + table]) */
static int32_t *RowAt(uint32_t tableAddr, int a)
{
    return *reinterpret_cast<int32_t *const *>(static_cast<uintptr_t>(tableAddr) + 4u * static_cast<uint32_t>(a));
}

}

/* 0x4B4D50 (cdecl, four stack arguments; ret 0). The original reads the two row values at b + 2 (the eight-byte header of
   each row is skipped), keeps the second value only when it is in 1..0x6C (else 0), and calls slot 4 of the event sender
   with (first, second, c, d, 0, 0, 0). The sender is the logic's +0x24 object. No checks on a or on the sender, as the original. */
void CC_CDECL S4R_EventSendTables_4B4D50(int a, int b, int c, int d)
{
    using namespace game::simulation;
    const int32_t first = RowAt(kRowTableAAddress, a)[b + 2];
    int32_t second = RowAt(kRowTableBAddress, a)[b + 2];

    const bool inRange = (first > 0 && first < 0x56) || (first > 0x64 && first < 0x74);
    if (!inRange)
        return;

    if (second <= 0 || second >= 0x6D)
        second = 0;

    void *const sender = reinterpret_cast<void *>(CLogic::Current()->effects);
    void *const *const vtable = *reinterpret_cast<void *const *const *>(sender);
    const EventSenderSlot4Fn slot4 = reinterpret_cast<EventSenderSlot4Fn>(vtable[EVENT_SENDER_SLOT_4 / 4u]);
    slot4(sender, first, second, c, d, 0, 0, 0);
}
