/* game/info/CResourceCollectorInfo.hpp - the info record CResourceCollectorInfo (RTTI; vtable 0x005D73A8, object 0x00793F20, record size 0x18).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8DC0,
   rebuilt in CResourceCollectorInfo.cpp as S4R_CResourceCollectorInfo_GetSize. The constructor 0x004A8DA0 is rebuilt as CResourceCollectorInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8D90. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 3 data references (no named function, and 3 in unnamed code); the constructor store at 0x004A8DAA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CRESOURCECOLLECTORINFO_HPP
#define S4R_CRESOURCECOLLECTORINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CResourceCollectorInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CResourceCollectorInfo_GetSize). */
    static constexpr uint32_t kSize = 0x18;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 22;
    /* the DLL storage of the object (0x793F20 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00793F20. */
    static CResourceCollectorInfo &Instance() { return *reinterpret_cast<CResourceCollectorInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8DA0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CResourceCollectorInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CResourceCollectorInfo) == CResourceCollectorInfo::kSize, "CResourceCollectorInfo is 0x18 bytes");
static_assert(offsetof(CResourceCollectorInfo, firstDword) == 0x04, "CResourceCollectorInfo: +0x04");
static_assert(offsetof(CResourceCollectorInfo, reserved) == 0x08, "CResourceCollectorInfo: rest of the record");

} /* namespace game::info */


#endif
