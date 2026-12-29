/* game/info/CWeaponSideBarInfo.hpp - the info record CWeaponSideBarInfo (RTTI; vtable 0x005D74E0, object 0x00794828, record size 0x3C).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9450,
   rebuilt in CWeaponSideBarInfo.cpp as S4R_CWeaponSideBarInfo_GetSize. The constructor 0x004A9430 is rebuilt as CWeaponSideBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9420. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A943A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CWEAPONSIDEBARINFO_HPP
#define S4R_CWEAPONSIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CWeaponSideBarInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D74E0u;
    /* The record size: slot 1 of the class returns it (S4R_CWeaponSideBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x3C;

    /* The object of the original: the global at 0x00794828. */
    static CWeaponSideBarInfo &Instance() { return s_instance; }
    static CWeaponSideBarInfo s_instance; /* 0x794828 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A9430 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CWeaponSideBarInfo) == CWeaponSideBarInfo::kSize, "CWeaponSideBarInfo is 0x3C bytes");
static_assert(offsetof(CWeaponSideBarInfo, firstDword) == 0x04, "CWeaponSideBarInfo: +0x04");
static_assert(offsetof(CWeaponSideBarInfo, reserved) == 0x08, "CWeaponSideBarInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9430, no arguments) and the slot-1 size function (0x004A9450). */
void CC_CDECL S4R_CWeaponSideBarInfo_Construct();
uint32_t CC_THISCALL S4R_CWeaponSideBarInfo_GetSize(game::info::CWeaponSideBarInfo *self);

#endif
