/* game/info/CSpecialistsInfo.hpp - the info record CSpecialistsInfo (RTTI; vtable 0x005D7414, object 0x00794550, record size 0x44).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9000,
   rebuilt in CSpecialistsInfo.cpp as S4R_CSpecialistsInfo_GetSize. The constructor 0x004A8FE0 is rebuilt as CSpecialistsInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8FD0. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::DispatchSelectedKind); the constructor store at 0x004A8FEA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSPECIALISTSINFO_HPP
#define S4R_CSPECIALISTSINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CSpecialistsInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D7414u;
    /* The record size: slot 1 of the class returns it (S4R_CSpecialistsInfo_GetSize). */
    static constexpr uint32_t kSize = 0x44;

    /* The object of the original: the global at 0x00794550. */
    static CSpecialistsInfo &Instance() { return s_instance; }
    static CSpecialistsInfo s_instance; /* 0x794550 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A8FE0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* 0x457BC0 (cdecl, the record and a second argument, ret 0; returns eax): the command of the selection for this record. Calls slot 0
       (Reset), counts the selected ids (0x794C0C..0x794C10) and, for each kind-1 object whose type is 0x2E..0x32, adds its amount to one of
       the record's 12-byte blocks at +0x20, +0x2C, +0x38, +0x14 or +8 (by the type). The original stores the count over the first
       argument; the event tests the second one, the panel flag (0x25C when set, else 0x25A). Sets +4 to 0x13. The SEH frame is not reproduced. */
    static uint32_t Command(CSpecialistsInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CSpecialistsInfo) == CSpecialistsInfo::kSize, "CSpecialistsInfo is 0x44 bytes");
static_assert(offsetof(CSpecialistsInfo, firstDword) == 0x04, "CSpecialistsInfo: +0x04");
static_assert(offsetof(CSpecialistsInfo, reserved) == 0x08, "CSpecialistsInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A8FE0, no arguments) and the slot-1 size function (0x004A9000). */
void CC_CDECL S4R_CSpecialistsInfo_Construct();
uint32_t CC_THISCALL S4R_CSpecialistsInfo_GetSize(game::info::CSpecialistsInfo *self);
uint32_t CC_CDECL S4R_CSpecialistsInfo_Command457BC0(game::info::CSpecialistsInfo *record, uint32_t flag); /* 0x457BC0 */

#endif
