/* game/info/CVehicleProductionInfo.hpp - the info record CVehicleProductionInfo (RTTI; vtable 0x005D73FC, object 0x00794698, record size 0x28).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8F80,
   rebuilt in CVehicleProductionInfo.cpp as S4R_CVehicleProductionInfo_GetSize. The constructor 0x004A8F60 is rebuilt as CVehicleProductionInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8F50. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A8F6A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CVEHICLEPRODUCTIONINFO_HPP
#define S4R_CVEHICLEPRODUCTIONINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CVehicleProductionInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CVehicleProductionInfo_GetSize). */
    static constexpr uint32_t kSize = 0x28;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 34;
    /* the DLL storage of the object (0x794698 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794698. */
    static CVehicleProductionInfo &Instance() { return *reinterpret_cast<CVehicleProductionInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8F60 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CVehicleProductionInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CVehicleProductionInfo) == CVehicleProductionInfo::kSize, "CVehicleProductionInfo is 0x28 bytes");
static_assert(offsetof(CVehicleProductionInfo, firstDword) == 0x04, "CVehicleProductionInfo: +0x04");
static_assert(offsetof(CVehicleProductionInfo, reserved) == 0x08, "CVehicleProductionInfo: rest of the record");

} /* namespace game::info */


#endif
