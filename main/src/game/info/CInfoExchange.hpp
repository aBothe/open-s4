/* game/info/CInfoExchange.hpp - the base class of the info exchange records of S4_Main.exe (RTTI .?AVCInfoExchange@@, type
   descriptor 0x62BE80). The original has no vtable for the base itself: every record class has a vtable of two slots, and the
   records derive from this class (the building records through CBuildingInfo).
   The records are global objects at fixed addresses in the 0x7939xx-0x794Bxx data. The start-up list constructs each one in its
   storage (the class's ConstructInstance, run once); no vtable of the original is written for them.
   Virtual slots, in the original's order: slot 0 Reset (0x4A95A0, shared by all records), slot 1 GetSize (the record's size in
   bytes, per class). Slot 2 is not in the original: TypeId, a per-class number that replaces the RTTI cast (__RTDynamicCast)
   of the original. There is no virtual destructor (the original's vtables have two slots only). Namespace game::info. */
#ifndef S4R_CINFOEXCHANGE_HPP
#define S4R_CINFOEXCHANGE_HPP

#include "msvc6.h"

namespace game::info {

class CInfoExchange {
public:
    /* 0x4A95A0 (virtual slot 0; thiscall, no arguments; ret 0): zeroes the data after the vtable pointer: the size (slot 1),
       then the dwords and bytes from +4 up to the size. For sizes of 4 or less nothing is cleared. */
    virtual void Reset();

    /* The size of the record in bytes (virtual slot 1; each class returns its constant). */
    virtual uint32_t GetSize() = 0;

    /* The type id of the record's class (virtual slot 2, appended; the classes return their kTypeId). */
    virtual uint32_t TypeId() const = 0;
};

static_assert(sizeof(CInfoExchange) == 4, "CInfoExchange is the vptr only");

} /* namespace game::info */

/* Hook entry point of game::info::CInfoExchange::Reset (CInfoExchange.cpp). */
void CC_THISCALL S4R_CInfoExchange_Reset(game::info::CInfoExchange *self);

#endif
