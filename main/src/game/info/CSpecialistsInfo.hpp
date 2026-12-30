/* game/info/CSpecialistsInfo.hpp - the info record CSpecialistsInfo (RTTI; vtable 0x005D7414, object 0x00794550, record size 0x44).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9000,
   rebuilt in CSpecialistsInfo.cpp as S4R_CSpecialistsInfo_GetSize. The constructor 0x004A8FE0 is rebuilt as CSpecialistsInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8FD0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::DispatchSelectedKind); the constructor store at 0x004A8FEA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSPECIALISTSINFO_HPP
#define S4R_CSPECIALISTSINFO_HPP

#include "game/GuiPercentRow.hpp"
#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CSpecialistsInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CSpecialistsInfo_GetSize). */
    static constexpr uint32_t kSize = 0x44;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 28;
    /* the DLL storage of the object (0x794550 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794550. */
    static CSpecialistsInfo &Instance() { return *reinterpret_cast<CSpecialistsInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A8FE0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CSpecialistsInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* 0x457BC0 (cdecl, the record and a second argument, ret 0; returns eax): the command of the selection for this record. Calls slot 0
       (Reset), counts the selected ids (0x794C0C..0x794C10) and, for each kind-1 object whose type is 0x2E..0x32, adds its amount to one of
       the record's 12-byte blocks at +0x20, +0x2C, +0x38, +0x14 or +8 (by the type). The original stores the count over the first
       argument; the event tests the second one, the panel flag (0x25C when set, else 0x25A). Sets +4 to 0x13. The SEH frame is not reproduced. */
    static uint32_t Command(CSpecialistsInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    game::GuiPercentRow rows[5]; /* +0x08: the rows of dialog 0x2C */
};

static_assert(sizeof(CSpecialistsInfo) == CSpecialistsInfo::kSize, "CSpecialistsInfo is 0x44 bytes");
static_assert(offsetof(CSpecialistsInfo, rows) == 0x08, "CSpecialistsInfo::rows");
static_assert(offsetof(CSpecialistsInfo, firstDword) == 0x04, "CSpecialistsInfo: +0x04");

} /* namespace game::info */

uint32_t CC_CDECL S4R_CSpecialistsInfo_Command457BC0(game::info::CSpecialistsInfo *record, uint32_t flag); /* 0x457BC0 */

#endif
