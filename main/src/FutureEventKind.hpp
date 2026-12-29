/* FutureEventKind.hpp - the kind argument of CFutureEvents::Schedule (see CFutureEvents.hpp).
 *
 * Schedule takes the kind as a dword, but only its low byte is stored, as the kind byte +0 of the record. Kind 0 means a free
 * record, so Schedule refuses it (it tests the full dword). The kinds below 10 have an expiry handler: Sweep calls the
 * thiscall function at 0x6501BC[kind] when a record of that kind expires. Kinds 10 and up are stored and expire without a handler.
 * The names are guesses: no handler has been identified yet, so the values are named by their handler slot only.
 */
#ifndef S4R_FUTUREEVENTKIND_HPP
#define S4R_FUTUREEVENTKIND_HPP

#include <stdint.h>

/* the value is the dword the caller passes (the stack argument of Schedule, ret 0x14); the record keeps only the low byte */
enum class FutureEventKind : uint32_t {
    None     = 0, /* refused by Schedule: 0 marks a free record */
    Slot1    = 1, /* expiry handler 0x6501BC[1] */
    Slot2    = 2, /* expiry handler 0x6501BC[2] */
    Slot3    = 3, /* expiry handler 0x6501BC[3] */
    Slot4    = 4, /* expiry handler 0x6501BC[4] */
    Slot5    = 5, /* expiry handler 0x6501BC[5] */
    Slot6    = 6, /* expiry handler 0x6501BC[6] */
    Slot7    = 7, /* expiry handler 0x6501BC[7] */
    Slot8    = 8, /* expiry handler 0x6501BC[8] */
    Slot9    = 9, /* expiry handler 0x6501BC[9] */
};
static_assert(sizeof(FutureEventKind) == 4, "Schedule takes the kind as a dword");

#endif
