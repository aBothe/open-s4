/**
 * @file FlyingPassengerList.cpp
 * @brief FlyingPassengerList (the passenger list of a flying entity, at +0x60), not a class of the original's own code
 * @details
 *   `src/game/simulation/FlyingPassengerList.cpp` (with `FlyingPassengerList.hpp` and `FlyingPassenger.hpp`)
 *   InsertN (0x4705E0, thiscall, ret 0xC): the fill insert of a VC6 vector. The in-place branch (capacity for count more
 *   records) moves the records after pos and fills the gap; the reallocation makes a block of size + max(size, count)
 *   records, copies the parts around the new ones, and frees the old block. The element copies go through CopyPassenger
 *   (0x470920), as in the original.
 *   CopyPassenger (0x470920, cdecl, ret 0): copies the three words of a record; a null destination is left alone.
 *   rebuilt (hooks)
 *
 *   The original's EH frame of the insert is not reproduced: an exception from the allocation propagates, as before.
 */

#include "msvc6_heap.h"
#include "msvc6.h"
#include "game/simulation/FlyingPassengerList.hpp"
#include "util/GameHeap.hpp"

namespace game::simulation {

/* 0x470920 (cdecl; see FlyingPassengerList.hpp) */
void FlyingPassengerList::CopyPassenger(FlyingPassenger *dst, const FlyingPassenger *src)
{
    if (dst == nullptr)
        return;
    dst->serial = src->serial;
    dst->id = src->id;
    dst->kindWord = src->kindWord;
}

/* 0x4705E0 (thiscall; see FlyingPassengerList.hpp) */
void FlyingPassengerList::InsertN(FlyingPassenger *pos, unsigned count, const FlyingPassenger *value)
{
    FlyingPassenger *oldEnd = last;
    if (count <= (unsigned)(end - last)) {
        /* the capacity holds count more records: the records from pos on move up by count */
        const unsigned after = (unsigned)(oldEnd - pos);
        if (after < count) {
            /* fewer records after pos than count: move them up, fill the new tail and then the gap */
            if (pos != oldEnd) {
                FlyingPassenger *dst = pos + count;
                for (FlyingPassenger *src = pos; src != oldEnd; src++, dst++)
                    CopyPassenger(dst, src);
            }
            FlyingPassenger *tail = oldEnd;
            for (unsigned i = count - after; i != 0; i--)
                CopyPassenger(tail++, value);
            for (FlyingPassenger *p = pos; p != oldEnd; p++)
                CopyPassenger(p, value);
        } else {
            /* the last count records go to the new tail; the rest moves up; then the gap is filled */
            if (count != 0) {
                FlyingPassenger *dst = last;
                for (FlyingPassenger *src = last - count; src != last; src++, dst++)
                    CopyPassenger(dst, src);
            }
            FlyingPassenger *dst = last;
            for (FlyingPassenger *src = last - count; src != pos;) {
                src--;
                dst--;
                CopyPassenger(dst, src);
            }
            for (FlyingPassenger *p = pos; p != pos + count; p++)
                CopyPassenger(p, value);
        }
        last = oldEnd + count;
        return;
    }

    /* reallocation: the new capacity is size + max(size, count) records */
    const unsigned size = Size();
    const unsigned grow = (size > count) ? size : count;
    const unsigned newCap = size + grow;
    FlyingPassenger *block = util::NewArray<FlyingPassenger>(newCap);
    FlyingPassenger *out = block;
    for (FlyingPassenger *src = first; src != pos; src++)
        CopyPassenger(out++, src);
    for (unsigned i = count; i != 0; i--)
        CopyPassenger(out++, value);
    for (FlyingPassenger *src = pos; src != last; src++)
        CopyPassenger(out++, src);
    if (first != nullptr)
        game_delete(first);
    end = block + newCap;
    first = block;
    last = block + size + count;
}

}

/* the hook entry for 0x4705E0 (thiscall; the stack arguments are pos, count and value) */
void CC_THISCALL S4R_FlyingPassengerList_InsertN(game::simulation::FlyingPassengerList *self, game::simulation::FlyingPassenger *pos,
                                                 unsigned count, const game::simulation::FlyingPassenger *value)
{
    self->InsertN(pos, count, value);
    S4R_NO_TAIL_JUMP();
}

/* the hook entry for 0x470920 (cdecl) */
void CC_CDECL S4R_FlyingPassenger_CopyPassenger(game::simulation::FlyingPassenger *dst, const game::simulation::FlyingPassenger *src)
{
    game::simulation::FlyingPassengerList::CopyPassenger(dst, src);
    S4R_NO_TAIL_JUMP();
}
