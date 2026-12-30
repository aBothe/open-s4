/* game/info/CVehicleInfo.hpp - the info record CVehicleInfo (RTTI; vtable 0x005D7420, object 0x00794058, record size 0x20).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9040,
   rebuilt in CVehicleInfo.cpp as S4R_CVehicleInfo_GetSize. The constructor 0x004A9020 is rebuilt as CVehicleInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9010. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 9 data references (CInputProcessor::SendEvent260AndRegister, CInputProcessor::DispatchSelectedKind, 0x554920, 0x555CA0, 0x557C60, 0x559150, 0x55A4B0); the constructor store at 0x004A902A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CVEHICLEINFO_HPP
#define S4R_CVEHICLEINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CVehicleInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CVehicleInfo_GetSize). */
    static constexpr uint32_t kSize = 0x20;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 32;
    /* the DLL storage of the object (0x794058 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794058. */
    static CVehicleInfo &Instance() { return *reinterpret_cast<CVehicleInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9020 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CVehicleInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: three rows of the selection count (filled by 0x46C500, shown by dialog 0x28): the row's kind (4, 1, 2) and the number
       of selected vehicles of it (war machines, warships, ferries). */
    struct Row {
        int32_t kind;
        int32_t count;
    };
    Row rows[3];
};

static_assert(sizeof(CVehicleInfo) == CVehicleInfo::kSize, "CVehicleInfo is 0x20 bytes");
static_assert(offsetof(CVehicleInfo, firstDword) == 0x04, "CVehicleInfo: +0x04");
static_assert(offsetof(CVehicleInfo, rows) == 0x08, "CVehicleInfo: rows");

} /* namespace game::info */


#endif
