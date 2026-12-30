/* game/info/CSettlerStatisticInfo.hpp - the info record CSettlerStatisticInfo (RTTI; vtable 0x005D7450, object 0x00794868, record size 0x148).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9140,
   rebuilt in CSettlerStatisticInfo.cpp as S4R_CSettlerStatisticInfo_GetSize. The constructor 0x004A9120 is rebuilt as CSettlerStatisticInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9110. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 4 data references (CInputProcessor::RegisterSettlerStatisticInfo, 0x5530C0, and 1 in unnamed code); the constructor store at 0x004A912A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSETTLERSTATISTICINFO_HPP
#define S4R_CSETTLERSTATISTICINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CSettlerStatisticInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CSettlerStatisticInfo_GetSize). */
    static constexpr uint32_t kSize = 0x148;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 25;
    /* the DLL storage of the object (0x794868 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794868. */
    static CSettlerStatisticInfo &Instance() { return *reinterpret_cast<CSettlerStatisticInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* the record as this class when source is one of this class (null otherwise): replaces the RTTI cast from CInfoExchange */
    static CSettlerStatisticInfo *FromExchange(void *source)
    {
        CInfoExchange *const exchange = static_cast<CInfoExchange *>(source);
        return exchange != nullptr && exchange->TypeId() == kTypeId ? static_cast<CSettlerStatisticInfo *>(exchange) : nullptr;
    }

    /* 0x004A9120 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CSettlerStatisticInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* 0x4572E0 (cdecl, the source object, a refresh byte and the detail flag byte; ret 0; returns eax): the command that fills this record. The source is
       cast to this class with __RTDynamicCast (CInfoExchange to CSettlerStatisticInfo); a null cast returns 0. Then the detail flag goes to +8 (set: the values come from the selected eco sector),
       the 36 (key, value) pairs at +0x28 are filled (keys are object types 0x1D..0x3F or others; values come from per-player tables and
       getters), the summary fields +0x14..+0x24 are set, +4 is 0x1D, and the event 0x25C (refresh set) or 0x25A goes to the event engine with
       the record as lParam. The SEH frame of the original is not reproduced. */
    static uint32_t Command(void *source, uint32_t refresh, uint32_t detailFlag);

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    /* one slot: with a non-zero flag (the key, 0x52F7C0 reads it as a flag) the value is shown on the slot's control */
    struct Slot {
        int32_t flag;
        int32_t value;
    };
    static_assert(sizeof(Slot) == 8, "CSettlerStatisticInfo::Slot");

    uint8_t selectFlag;  /* +0x08: when 0, control 0x546 of dialog 0x1F is selected */
    uint8_t unnamed09[3];
    int32_t value54B;    /* +0x0C: the dwords of dialog 0x1F (the names are guesses from the controls they fill) */
    int32_t numerator;   /* +0x10 */
    int32_t denominator; /* +0x14 */
    int32_t value551;    /* +0x18 */
    int32_t value552;    /* +0x1C */
    int32_t firstValue;  /* +0x20 */
    int32_t value54D;    /* +0x24 */
    Slot slots[36];      /* +0x28 */
};

static_assert(sizeof(CSettlerStatisticInfo) == CSettlerStatisticInfo::kSize, "CSettlerStatisticInfo is 0x148 bytes");
static_assert(offsetof(CSettlerStatisticInfo, selectFlag) == 0x08, "CSettlerStatisticInfo::selectFlag");
static_assert(offsetof(CSettlerStatisticInfo, value54B) == 0x0C, "CSettlerStatisticInfo::value54B");
static_assert(offsetof(CSettlerStatisticInfo, value54D) == 0x24, "CSettlerStatisticInfo::value54D");
static_assert(offsetof(CSettlerStatisticInfo, slots) == 0x28, "CSettlerStatisticInfo::slots");
static_assert(offsetof(CSettlerStatisticInfo, firstDword) == 0x04, "CSettlerStatisticInfo: +0x04");

} /* namespace game::info */

uint32_t CC_CDECL S4R_CSettlerStatisticInfo_Command4572E0(void *source, uint32_t refresh, uint32_t detailFlag); /* 0x4572E0 */

#endif
