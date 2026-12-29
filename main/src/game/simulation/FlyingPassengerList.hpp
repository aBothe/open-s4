/* game/simulation/FlyingPassengerList.hpp - the passenger list of a flying entity (IFlyingEntity::passengers, at +0x60 of the entity).
   It is the VC6 vector of FlyingPassenger records as the original lays it out: an allocator byte at +0x60, _First at +0x64,
   _Last at +0x68 and _End at +0x6C. InsertN is the original's fill insert (0x4705E0, thiscall, ret 0xC), used by PushBack and
   by the other callers of 0x4705E0. CopyPassenger is the element copy the insert uses (0x470920, cdecl, ret 0). */
#ifndef S4R_FLYINGPASSENGERLIST_HPP
#define S4R_FLYINGPASSENGERLIST_HPP

#include "msvc6.h"
#include "game/objects/FlyingPassenger.hpp"

namespace game::simulation {

class FlyingPassengerList {
public:
    uint8_t alloc;            /* +0x00: the allocator object (1 byte, padded to 4); not read by the rebuild */
    uint8_t pad1[3];          /* +0x01 */
    FlyingPassenger *first;   /* +0x04: _First, the first record */
    FlyingPassenger *last;    /* +0x08: _Last, one past the last record */
    FlyingPassenger *end;     /* +0x0C: _End, one past the capacity */

    /* the number of records (the original's (last - first) / 12) */
    unsigned Size() const { return first ? (unsigned)(last - first) : 0; }

    /* the usual push_back: the insert of one record at the end */
    void PushBack(const FlyingPassenger &value) { InsertN(last, 1, &value); }

    /* 0x4705E0 (thiscall, three stack arguments: pos, count, value; ret 0xC): inserts count copies of *value at pos. When the
       capacity does not hold count more records, the storage is replaced by a block of size + max(size, count) records
       (game_new), and the old block is freed (game_delete). */
    void InsertN(FlyingPassenger *pos, unsigned count, const FlyingPassenger *value);

    /* the vector's destructor (0x4705A0 in the exe): the records are freed, the three pointers zeroed */
    void Destroy()
    {
        msvc6::OperatorDelete(first);
        first = nullptr;
        last = nullptr;
        end = nullptr;
    }

    /* 0x470920 (cdecl, two stack arguments; ret 0): copies the record src to dst; a null dst is left alone */
    static void CopyPassenger(FlyingPassenger *dst, const FlyingPassenger *src);
};

static_assert(sizeof(FlyingPassengerList) == 0x10, "FlyingPassengerList is 0x10 bytes");
static_assert(offsetof(FlyingPassengerList, first) == 0x04, "FlyingPassengerList::first");
static_assert(offsetof(FlyingPassengerList, last) == 0x08, "FlyingPassengerList::last");
static_assert(offsetof(FlyingPassengerList, end) == 0x0C, "FlyingPassengerList::end");

}

/* the hook entry for 0x4705E0 (thiscall: the list in ecx; pos, count and value are the stack arguments; ret 0xC) */
void CC_THISCALL S4R_FlyingPassengerList_InsertN(game::simulation::FlyingPassengerList *self, game::simulation::FlyingPassenger *pos,
                                                 unsigned count, const game::simulation::FlyingPassenger *value);

/* the hook entry for 0x470920 (cdecl: dst and src are the stack arguments; ret 0) */
void CC_CDECL S4R_FlyingPassenger_CopyPassenger(game::simulation::FlyingPassenger *dst, const game::simulation::FlyingPassenger *src);

#endif
