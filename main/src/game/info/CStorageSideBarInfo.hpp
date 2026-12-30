/* game/info/CStorageSideBarInfo.hpp - the info record CStorageSideBarInfo (RTTI; vtable 0x005D7510, object 0x00794078, record size 0x60).
   Slot 0 of the vtable is the shared Reset (CInfoExchange, 0x4A95A0); slot 1 is the size function 0x004A9550,
   rebuilt in CStorageSideBarInfo.cpp as S4R_CStorageSideBarInfo_GetSize. The constructor 0x004A9530 is rebuilt as CStorageSideBarInfo::Construct and hooked;
   the CRT's static initializer calls it through the thunk 0x004A9520. Fields: the constructor clears +0x04 and stores the vtable at +0x00; the other fields are not decoded yet.
   Readers (Ghidra XrefsAll, the object address): 3 data references (CStorageBuildingRole::SetKeyState, and 2 in unnamed code); the constructor store at 0x004A953A.
   The original's other data is not decoded; the object is a fixed-address global, read through Instance(). */
#ifndef S4R_CSTORAGESIDEBARINFO_HPP
#define S4R_CSTORAGESIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"
#include "game/info/KeyStatePair.hpp"

namespace game::info {

class CStorageSideBarInfo final : public CInfoExchange {
public:
    /* The record size: slot 1 of the class returns it (S4R_CStorageSideBarInfo_GetSize). */
    static constexpr uint32_t kSize = 0x60;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 30;
    /* the DLL storage of the object (0x794078 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00794078. */
    static CStorageSideBarInfo &Instance() { return *reinterpret_cast<CStorageSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004A9530 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00. Named method, not a C++ constructor: the object
       is at a fixed address. */
    CStorageSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: one (key, state) pair per storage key, filled by CStorageBuildingRole::SendSideBarInfo */
    KeyStatePair keys[0x2B];
    uint8_t unnamed5E[2];
};

static_assert(sizeof(CStorageSideBarInfo) == CStorageSideBarInfo::kSize, "CStorageSideBarInfo is 0x60 bytes");
static_assert(offsetof(CStorageSideBarInfo, firstDword) == 0x04, "CStorageSideBarInfo: +0x04");
static_assert(offsetof(CStorageSideBarInfo, keys) == 0x08, "CStorageSideBarInfo: +0x08");

} /* namespace game::info */


#endif
