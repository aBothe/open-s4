/* game/info/CMagicSpellSideBarInfo.hpp - the info record CMagicSpellSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007941a8.
   Vtable 0x005d74b0 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9350), constructor 0x004a9330.
   Magic spell side bar entry. Registered as the target of a logic command by 0x4ACCE0 (the command function 0x4750B0 gets this record as its first argument). */
#ifndef S4R_CMAGICSPELLSIDEBARINFO_HPP
#define S4R_CMAGICSPELLSIDEBARINFO_HPP

#include <stdint.h>
#include <stddef.h>
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CMagicSpellSideBarInfo final : public CInfoExchange {
public:
    /* The object at 0x007941a8 (a global of the original; the accessor is the only place of its address). */
    static CMagicSpellSideBarInfo &Instance() { return *reinterpret_cast<CMagicSpellSideBarInfo *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();
    /* the record as this class when source is one of this class (null otherwise): replaces the RTTI cast from CInfoExchange */
    static CMagicSpellSideBarInfo *FromExchange(void *source)
    {
        CInfoExchange *const exchange = static_cast<CInfoExchange *>(source);
        return exchange != nullptr && exchange->TypeId() == kTypeId ? static_cast<CMagicSpellSideBarInfo *>(exchange) : nullptr;
    }
    /* The size of the record: slot 1 returns it (0x004a9350: mov eax, 0x88). */
    static constexpr uint32_t kSize = 0x88;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 17;
    /* the DLL storage of the object (0x7941A8 in the exe): Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The constructor (0x004a9330): clears the first data dword and stores the vtable at +0. */
    CMagicSpellSideBarInfo();
    uint32_t GetSize() override { return kSize; }
    uint32_t TypeId() const override { return kTypeId; }

    /* one of the eight entries that 0x474B50 fills (the entry i of the walk of the local player's groups): the index i, the first
       value (0x4B7540 (player, i, 0)), the second value (0x4B7310 (player, i)) and the quotient 100 * second / third (0x4B72F0 (player)
       is the divisor, the quotient is 0 when it is not positive) */
    struct Entry {
        uint32_t index;     /* +0x0 */
        uint32_t first;     /* +0x4 */
        int32_t  quotient;  /* +0x8 */
        uint32_t second;    /* +0xC */
    };

    uint32_t kind;  /* +0x4: cleared by the constructor; set to 0x1A by 0x474B50 */
    Entry    entries[8];  /* +0x8: filled by 0x474B50 (CGroupMgr::FillMagicSpellSideBar) */
};

static_assert(sizeof(CMagicSpellSideBarInfo) == CMagicSpellSideBarInfo::kSize, "CMagicSpellSideBarInfo: size");
static_assert(offsetof(CMagicSpellSideBarInfo, kind) == 0x4, "CMagicSpellSideBarInfo::kind");
static_assert(offsetof(CMagicSpellSideBarInfo, entries) == 0x8, "CMagicSpellSideBarInfo::entries");
static_assert(sizeof(CMagicSpellSideBarInfo::Entry) == 0x10, "CMagicSpellSideBarInfo::Entry");

} /* namespace game::info */


#endif
