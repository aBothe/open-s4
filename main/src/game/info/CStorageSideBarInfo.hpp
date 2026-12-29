/* game/info/CStorageSideBarInfo.hpp - the info record CStorageSideBarInfo (RTTI; vtable 0x005D7510, object 0x00794078, record size 0x60).
   Slot 0 of the vtable is the shared Reset (CInfoRecord, 0x4A95A0); slot 1 is the size function 0x004A9550,
   rebuilt in CStorageSideBarInfo.cpp as S4R_CStorageSideBarInfo_GetSize. The constructor 0x004A9530 is rebuilt as CStorageSideBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9520. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 3 data references (CStorageBuildingRole::SetKeyState, and 2 in unnamed code); the constructor store at 0x004A953A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSTORAGESIDEBARINFO_HPP
#define S4R_CSTORAGESIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CStorageSideBarInfo : public CInfoRecord {
public:
    /* The game's vtable of the class (slot 0: the shared Reset, slot 1: the size function); the constructor stores
       its address at +0x00. Not a vtable of ours. */
    static inline const uint32_t kVTable = 0x005D7510u;
    /* The record size: slot 1 of the class returns it (S4R_CStorageSideBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x60;

    /* The object of the original: the global at 0x00794078. */
    static CStorageSideBarInfo &Instance() { return s_instance; }
    static CStorageSideBarInfo s_instance; /* 0x794078 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */

    /* 0x004A9530 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    void Construct();

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(CStorageSideBarInfo) == CStorageSideBarInfo::kSize, "CStorageSideBarInfo is 0x60 bytes");
static_assert(offsetof(CStorageSideBarInfo, firstDword) == 0x04, "CStorageSideBarInfo: +0x04");
static_assert(offsetof(CStorageSideBarInfo, reserved) == 0x08, "CStorageSideBarInfo: rest of the record");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004A9530, no arguments) and the slot-1 size function (0x004A9550). */
void CC_CDECL S4R_CStorageSideBarInfo_Construct();
uint32_t CC_THISCALL S4R_CStorageSideBarInfo_GetSize(game::info::CStorageSideBarInfo *self);

#endif
