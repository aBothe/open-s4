/* game/info/CSettlerStatisticInfo.hpp - the info record CSettlerStatisticInfo (RTTI; vtable 0x005D7450, object 0x00794868, record size 0x148).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9140,
   rebuilt in CSettlerStatisticInfo.cpp as S4R_CSettlerStatisticInfo_GetSize. The constructor 0x004A9120 is rebuilt as CSettlerStatisticInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9110. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 4 data references (CInputProcessor::RegisterSettlerStatisticInfo, 0x5530C0, and 1 in unnamed code); the constructor store at 0x004A912A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSETTLERSTATISTICINFO_HPP
#define S4R_CSETTLERSTATISTICINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CSettlerStatisticInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D7450u;
    /* The record size: slot 1 of the class returns it (S4R_CSettlerStatisticInfo_GetSize). */
    static constexpr uint32_t kSize = 0x148;

    /* The object of the original: the global at 0x00794868. */
    static CSettlerStatisticInfo &Instance() { return s_instance; }
    static CSettlerStatisticInfo s_instance; /* 0x794868 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A9120 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* 0x4572E0 (cdecl, the source object, a refresh byte and the detail flag byte; ret 0; returns eax): the command that fills this record. The source is
       cast to this class with __RTDynamicCast (CInfoExchange to CSettlerStatisticInfo); a null cast returns 0. Then the detail flag goes to +8 (set: the values come from the selected eco sector),
       the 36 (key, value) pairs at +0x28 are filled (keys are object types 0x1D..0x3F or others; values come from per-player tables and
       getters), the summary fields +0x14..+0x24 are set, +4 is 0x1D, and the event 0x25C (refresh set) or 0x25A goes to the event engine with
       the record as lParam. The SEH frame of the original is not reproduced. */
    static uint32_t Command(void *source, uint32_t refresh, uint32_t detailFlag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CSettlerStatisticInfo) == CSettlerStatisticInfo::kSize, "CSettlerStatisticInfo is 0x148 bytes");
static_assert(offsetof(CSettlerStatisticInfo, firstDword) == 0x04, "CSettlerStatisticInfo: +0x04");
static_assert(offsetof(CSettlerStatisticInfo, reserved) == 0x08, "CSettlerStatisticInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9120, no arguments) and the slot-1 size function (0x004A9140). */
void CC_CDECL S4R_CSettlerStatisticInfo_Construct();
uint32_t CC_THISCALL S4R_CSettlerStatisticInfo_GetSize(game::info::CSettlerStatisticInfo *self);
uint32_t CC_CDECL S4R_CSettlerStatisticInfo_Command4572E0(void *source, uint32_t refresh, uint32_t detailFlag); /* 0x4572E0 */

#endif
