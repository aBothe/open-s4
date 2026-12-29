/* game/info/CVehicleLoadInfo.hpp - the info record CVehicleLoadInfo (RTTI; vtable 0x005D742C, object 0x00794290, record size 0x104).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9080,
   rebuilt in CVehicleLoadInfo.cpp as S4R_CVehicleLoadInfo_GetSize. The constructor 0x004A9060 is rebuilt as CVehicleLoadInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9050. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 4 data references (no named function, and 4 in unnamed code); the constructor store at 0x004A906A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CVEHICLELOADINFO_HPP
#define S4R_CVEHICLELOADINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CVehicleLoadInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CVehicleLoadInfo_GetSize). */
    static constexpr uint32_t kSize = 0x104;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 33;
    /* the DLL storage of the object (0x794290 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794290. */
    static CVehicleLoadInfo &Instance() { return *reinterpret_cast<CVehicleLoadInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9060 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CVehicleLoadInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CVehicleLoadInfo) == CVehicleLoadInfo::kSize, "CVehicleLoadInfo is 0x104 bytes");
static_assert(offsetof(CVehicleLoadInfo, firstDword) == 0x04, "CVehicleLoadInfo: +0x04");
static_assert(offsetof(CVehicleLoadInfo, reserved) == 0x08, "CVehicleLoadInfo: rest of the record");

} /* namespace game::info */


#endif
