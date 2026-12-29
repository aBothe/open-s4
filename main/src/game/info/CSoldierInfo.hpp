/* game/info/CSoldierInfo.hpp - the info record CSoldierInfo (RTTI; vtable 0x005D7408, object 0x00794A20, record size 0x98).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A8FC0,
   rebuilt in CSoldierInfo.cpp as S4R_CSoldierInfo_GetSize. The constructor 0x004A8FA0 is rebuilt as CSoldierInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8F90. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::DispatchSelectedKind); the constructor store at 0x004A8FAA.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSOLDIERINFO_HPP
#define S4R_CSOLDIERINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CSoldierInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D7408u;
    /* The record size: slot 1 of the class returns it (S4R_CSoldierInfo_GetSize). */
    static constexpr uint32_t kSize = 0x98;

    /* The object of the original: the global at 0x00794A20. */
    static CSoldierInfo &Instance() { return s_instance; }
    static CSoldierInfo s_instance; /* 0x794A20 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A8FA0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* 0x457970 (cdecl, the record and a second argument, ret 0; returns eax): the command of the settler-kind selection for this record.
       Calls slot 0 (Reset), then counts the selected ids (0x794C0C..0x794C10, 2 bytes each). The original stores that count over the
       first argument's stack slot; the event tests the second one, the panel flag (0x25C when set, else 0x25A). Each selected object of kind 1 whose
       type is 0x1D..0x3F adds its amount to one of the record's 12-byte blocks, then the record's +0x8C, +0x90 and +0x94 are set. The SEH
       frame of the original is not reproduced. */
    static uint32_t Command(CSoldierInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CSoldierInfo) == CSoldierInfo::kSize, "CSoldierInfo is 0x98 bytes");
static_assert(offsetof(CSoldierInfo, firstDword) == 0x04, "CSoldierInfo: +0x04");
static_assert(offsetof(CSoldierInfo, reserved) == 0x08, "CSoldierInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A8FA0, no arguments) and the slot-1 size function (0x004A8FC0). */
void CC_CDECL S4R_CSoldierInfo_Construct();
uint32_t CC_THISCALL S4R_CSoldierInfo_GetSize(game::info::CSoldierInfo *self);
uint32_t CC_CDECL S4R_CSoldierInfo_Command457970(game::info::CSoldierInfo *record, uint32_t flag); /* 0x457970 */

#endif
