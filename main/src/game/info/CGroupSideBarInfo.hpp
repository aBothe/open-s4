/* game/info/CGroupSideBarInfo.hpp - the info record CGroupSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794b58.
   Vtable 0x005d74bc (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9390), constructor 0x004a9370.
   Group side bar entry. Registered as the target of a logic command by 0x4ACCB0 (the command function 0x475090 gets this record as its first argument). */
#ifndef S4R_CGROUPSIDEBARINFO_HPP
#define S4R_CGROUPSIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CGroupSideBarInfo final : public CInfoExchange {
public:
    /* The object at 0x00794b58 (a global of the original; the accessor is the only place of its address). */
    static CGroupSideBarInfo &Instance() { return *reinterpret_cast<CGroupSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* the record as this class when source is one of this class (null otherwise): replaces the RTTI cast from CInfoExchange */
    static CGroupSideBarInfo *FromExchange(void *source)
    {
        CInfoExchange *const exchange = static_cast<CInfoExchange *>(source);
        return exchange != nullptr && exchange->TypeId() == kTypeId ? static_cast<CGroupSideBarInfo *>(exchange) : nullptr;
    }
    /* The size of the record: slot 1 returns it (0x004a9390: mov eax, 0x2c). */
    static constexpr uint32_t kSize = 0x2c;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 14;
    /* the DLL storage of the object (0x794B58 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a9370): clears the first data dword and stores the vtable at +0. */
    CGroupSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0x24];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CGroupSideBarInfo) == CGroupSideBarInfo::kSize, "CGroupSideBarInfo: size");
static_assert(offsetof(CGroupSideBarInfo, kind) == 0x4, "CGroupSideBarInfo::kind");

} /* namespace game::info */


#endif
