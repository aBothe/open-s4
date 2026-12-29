/* game/info/CResourceUpgradeInfo.hpp - the info record CResourceUpgradeInfo (RTTI; vtable 0x005D73B4, object 0x00794AB8, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8E00,
   rebuilt in CResourceUpgradeInfo.cpp as S4R_CResourceUpgradeInfo_GetSize. The constructor 0x004A8DE0 is rebuilt as CResourceUpgradeInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8DD0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 5 data references (no named function, and 5 in unnamed code); the constructor store at 0x004A8DEA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CRESOURCEUPGRADEINFO_HPP
#define S4R_CRESOURCEUPGRADEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CResourceUpgradeInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CResourceUpgradeInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 23;
    /* the DLL storage of the object (0x794AB8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794AB8. */
    static CResourceUpgradeInfo &Instance() { return *reinterpret_cast<CResourceUpgradeInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8DE0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CResourceUpgradeInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CResourceUpgradeInfo) == CResourceUpgradeInfo::kSize, "CResourceUpgradeInfo is 0x34 bytes");
static_assert(offsetof(CResourceUpgradeInfo, firstDword) == 0x04, "CResourceUpgradeInfo: +0x04");
static_assert(offsetof(CResourceUpgradeInfo, reserved) == 0x08, "CResourceUpgradeInfo: rest of the record");

} /* namespace game::info */


#endif
