/* game/info/CPortGoodsOutBarInfo.hpp - the info record CPortGoodsOutBarInfo (RTTI; vtable 0x005D74EC, object 0x00793F38, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9490,
   rebuilt in CPortGoodsOutBarInfo.cpp as S4R_CPortGoodsOutBarInfo_GetSize. The constructor 0x004A9470 is rebuilt as CPortGoodsOutBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9460. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A947A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CPORTGOODSOUTBARINFO_HPP
#define S4R_CPORTGOODSOUTBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CPortGoodsOutBarInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D74ECu;
    /* The record size: slot 1 of the class returns it (S4R_CPortGoodsOutBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;

    /* The object of the original: the global at 0x00793F38. */
    static CPortGoodsOutBarInfo &Instance() { return s_instance; }
    static CPortGoodsOutBarInfo s_instance; /* 0x793F38 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A9470 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CPortGoodsOutBarInfo) == CPortGoodsOutBarInfo::kSize, "CPortGoodsOutBarInfo is 0x34 bytes");
static_assert(offsetof(CPortGoodsOutBarInfo, firstDword) == 0x04, "CPortGoodsOutBarInfo: +0x04");
static_assert(offsetof(CPortGoodsOutBarInfo, reserved) == 0x08, "CPortGoodsOutBarInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9470, no arguments) and the slot-1 size function (0x004A9490). */
void CC_CDECL S4R_CPortGoodsOutBarInfo_Construct();
uint32_t CC_THISCALL S4R_CPortGoodsOutBarInfo_GetSize(game::info::CPortGoodsOutBarInfo *self);

#endif
