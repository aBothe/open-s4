/* game/info/CInfoRecord.hpp - the shared layout of the fixed-address info records of the original (the RTTI classes
   CBarracksInfo, CVehicleInfo, CStorageSideBarInfo and about 30 others, see the README). Each record is a global object at
   a fixed address in the 0x7939xx-0x794Bxx data: a vtable pointer at +0 and the record's own data after it.

   The vtables of the records have two virtual functions of their own (slot 0 and slot 1) and the classes share the
   same slot 0: the Reset at 0x4A95A0 (S4R_CInfoRecord_Reset). Slot 1 is the size of the record in bytes: a per-class
   function that returns a constant (for example 0x4A8CC0 returns 8, CInfoExchangeEx). Reset calls slot 1, then zeroes
   the data after the vtable pointer (size - 4 bytes from +4). The constructor of each record clears the first data dword
   (+4, for CInfoExchangeEx at 0x4A8CA0: mov [0x7940DC], 0) and stores its vtable at +0; the constructors are per class.

   The names of the records are the RTTI names; the subgroup of each class (side bar, building, vehicle and so on) is in
   its own header. A record's data fields are not known yet, so only the size is named.

   Namespace game::info: the records are game data of the menus and the economy, not of one subsystem. */
#ifndef S4R_CINFORECORD_HPP
#define S4R_CINFORECORD_HPP

#include "msvc6.h"

namespace game::info {

/* The common part of every record: the vtable pointer that the constructor stores. */
struct CInfoRecord {
    const void *vtable; /* +0x00 */
    /* The data follows, its size is the value of virtual slot 1 of the record's class. */

    /* 0x4A95A0 (thiscall, no arguments; ret 0): virtual slot 0 of every record class that shares it. Zeroes the data
       after the vtable pointer: size = slot 1 (virtual), then the dwords and bytes from +4 up to size. For sizes of 4 or
       less nothing is cleared. */
    void Reset();

    /* The size of the record: virtual slot 1 of its class (the vtable of the record, at +0). */
    uint32_t Size();
};

static_assert(sizeof(CInfoRecord) == 4, "CInfoRecord is the vtable pointer only");

} /* namespace game::info */

/* Hook entry point of game::info::CInfoRecord::Reset (CInfoRecord.cpp). */
void CC_THISCALL S4R_CInfoRecord_Reset(game::info::CInfoRecord *self);

#endif
