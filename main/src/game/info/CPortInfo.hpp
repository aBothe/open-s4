/* game/info/CPortInfo.hpp - the info record CPortInfo (RTTI; vtable 0x005D73CC, object 0x00794660, record size 0x34).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A8E80,
   rebuilt in CPortInfo.cpp as S4R_CPortInfo_GetSize. The constructor 0x004A8E60 is rebuilt as CPortInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A8E50. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 2 data references (no named function, and 2 in unnamed code); the constructor store at 0x004A8E6A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CPORTINFO_HPP
#define S4R_CPORTINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CPortInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D73CCu;
    /* The record size: slot 1 of the class returns it (S4R_CPortInfo_GetSize). */
    static constexpr uint32_t kSize = 0x34;

    /* The object of the original: the global at 0x00794660. */
    static CPortInfo &Instance() { return s_instance; }
    static CPortInfo s_instance; /* 0x794660 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A8E60 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CPortInfo) == CPortInfo::kSize, "CPortInfo is 0x34 bytes");
static_assert(offsetof(CPortInfo, firstDword) == 0x04, "CPortInfo: +0x04");
static_assert(offsetof(CPortInfo, reserved) == 0x08, "CPortInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A8E60, no arguments) and the slot-1 size function (0x004A8E80). */
void CC_CDECL S4R_CPortInfo_Construct();
uint32_t CC_THISCALL S4R_CPortInfo_GetSize(game::info::CPortInfo *self);

#endif
