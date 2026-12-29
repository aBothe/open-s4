/* game/info/CMagicSpellSideBarInfo.hpp - the info record CMagicSpellSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007941a8.
   Vtable 0x005d74b0 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9350), constructor 0x004a9330.
   Magic spell side bar entry. Registered as the target of a logic command by 0x4ACCE0 (the command function 0x4750B0 gets this record as its first argument). */
#ifndef S4R_CMAGICSPELLSIDEBARINFO_HPP
#define S4R_CMAGICSPELLSIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CMagicSpellSideBarInfo : public CInfoRecord {
public:
    /* The object at 0x007941a8 (a global of the original; the accessor is the only place of its address). */
    static CMagicSpellSideBarInfo &Instance() { return s_instance; }
    static CMagicSpellSideBarInfo s_instance; /* 0x7941A8 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d74b0u;
    /* The size of the record: slot 1 returns it (0x004a9350: mov eax, 0x88). */
    static constexpr uint32_t kSize = 0x88;

    /* The constructor (0x004a9330): clears the first data dword and stores the vtable at +0. */
    void Construct();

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

/* Hook entry points: the constructor (0x004a9330) and the slot 1 size function (0x004a9350). */
void S4R_CMagicSpellSideBarInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CMagicSpellSideBarInfo_GetSize(game::info::CMagicSpellSideBarInfo *self);

#endif
