/* game/info/CWeaponSideBarInfo.hpp - the info record CWeaponSideBarInfo (RTTI; vtable 0x005D74E0, object 0x00794828, record size 0x3C).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9450,
   rebuilt in CWeaponSideBarInfo.cpp as S4R_CWeaponSideBarInfo_GetSize. The constructor 0x004A9430 is rebuilt as CWeaponSideBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9420. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A943A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CWEAPONSIDEBARINFO_HPP
#define S4R_CWEAPONSIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CWeaponSideBarInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CWeaponSideBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x3C;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 35;
    /* the DLL storage of the object (0x794828 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794828. */
    static CWeaponSideBarInfo &Instance() { return *reinterpret_cast<CWeaponSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9430 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CWeaponSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    /* one record of dialog 0x2E */
    struct Record {
        uint8_t code;    /* +0 */
        uint8_t pad01[3];
        int32_t value;   /* +4 */
        uint8_t percent; /* +8 */
        uint8_t pad09[3];
    };
    static_assert(sizeof(Record) == 0x0C, "CWeaponSideBarInfo::Record");

    uint8_t flag08; /* +0x08: the flag of dialog 0x2E */
    uint8_t unnamed09[3];
    Record records[4]; /* +0x0C */
};

static_assert(sizeof(CWeaponSideBarInfo) == CWeaponSideBarInfo::kSize, "CWeaponSideBarInfo is 0x3C bytes");
static_assert(offsetof(CWeaponSideBarInfo, flag08) == 0x08, "CWeaponSideBarInfo::flag08");
static_assert(offsetof(CWeaponSideBarInfo, records) == 0x0C, "CWeaponSideBarInfo::records");
static_assert(offsetof(CWeaponSideBarInfo, firstDword) == 0x04, "CWeaponSideBarInfo: +0x04");

} /* namespace game::info */


#endif
