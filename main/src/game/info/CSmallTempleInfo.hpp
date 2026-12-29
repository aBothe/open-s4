/* game/info/CSmallTempleInfo.hpp - the info record CSmallTempleInfo (RTTI; vtable 0x005D73E4, object 0x007944A8, record size 0x1C).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A8F00,
   rebuilt in CSmallTempleInfo.cpp as S4R_CSmallTempleInfo_GetSize. The constructor 0x004A8EE0 is rebuilt as CSmallTempleInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8ED0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 1 data references (no named function, and 1 in unnamed code); the constructor store at 0x004A8EEA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSMALLTEMPLEINFO_HPP
#define S4R_CSMALLTEMPLEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CBuildingInfo.hpp"

namespace game::info {

class CSmallTempleInfo final : public CBuildingInfo {
public:
    /* The record size: slot 1 of the class returns it (S4R_CSmallTempleInfo_GetSize). */
    static constexpr uint32_t kSize = 0x1C;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 26;
    /* the DLL storage of the object (0x7944A8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x007944A8. */
    static CSmallTempleInfo &Instance() { return *reinterpret_cast<CSmallTempleInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8EE0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CSmallTempleInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CSmallTempleInfo) == CSmallTempleInfo::kSize, "CSmallTempleInfo is 0x1C bytes");
static_assert(offsetof(CSmallTempleInfo, firstDword) == 0x04, "CSmallTempleInfo: +0x04");
static_assert(offsetof(CSmallTempleInfo, reserved) == 0x08, "CSmallTempleInfo: rest of the record");

} /* namespace game::info */


#endif
