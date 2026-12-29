/* game/info/CSettlerProductionInfo.hpp - the info record CSettlerProductionInfo (RTTI; vtable 0x005D745C, object 0x00794108, record size 0xA0).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9180,
   rebuilt in CSettlerProductionInfo.cpp as S4R_CSettlerProductionInfo_GetSize. The constructor 0x004A9160 is rebuilt as CSettlerProductionInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9150. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (CInputProcessor::RegisterSettlerProductionInfo); the constructor store at 0x004A916A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSETTLERPRODUCTIONINFO_HPP
#define S4R_CSETTLERPRODUCTIONINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CSettlerProductionInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D745Cu;
    /* The record size: slot 1 of the class returns it (S4R_CSettlerProductionInfo_GetSize). */
    static constexpr uint32_t kSize = 0xA0;

    /* The object of the original: the global at 0x00794108. */
    static CSettlerProductionInfo &Instance() { return s_instance; }
    static CSettlerProductionInfo s_instance; /* 0x794108 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A9160 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* 0x457620 (cdecl, the record and the flag byte, ret 0; returns eax): the command the logic table runs for this record. Calls slot 0
       (Reset), then fills the record from the cursor object (0x458000) when it belongs to the local player: a loop over five keys
       (0x30, 0x32, 0x31, 0x2E, 0x2F) of 0x18-byte blocks, and the flag bytes of the blocks. Sends the event 0x25C (flag set) or 0x25A with
       the record as lParam. The SEH frame of the original is not reproduced. */
    static uint32_t Command(CSettlerProductionInfo *record, uint32_t flag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CSettlerProductionInfo) == CSettlerProductionInfo::kSize, "CSettlerProductionInfo is 0xA0 bytes");
static_assert(offsetof(CSettlerProductionInfo, firstDword) == 0x04, "CSettlerProductionInfo: +0x04");
static_assert(offsetof(CSettlerProductionInfo, reserved) == 0x08, "CSettlerProductionInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9160, no arguments) and the slot-1 size function (0x004A9180). */
void CC_CDECL S4R_CSettlerProductionInfo_Construct();
uint32_t CC_THISCALL S4R_CSettlerProductionInfo_GetSize(game::info::CSettlerProductionInfo *self);
uint32_t CC_CDECL S4R_CSettlerProductionInfo_Command457620(game::info::CSettlerProductionInfo *record, uint32_t flag); /* 0x457620 */

#endif
