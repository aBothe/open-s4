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
    static CMagicSpellSideBarInfo &Instance() { return GAME_VAR(CMagicSpellSideBarInfo, 0x007941a8); }
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static constexpr uint32_t kVtable = 0x005d74b0;
    /* The size of the record: slot 1 returns it (0x004a9350: mov eax, 0x88). */
    static constexpr uint32_t kSize = 0x88;

    /* The constructor (0x004a9330): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t field04;  /* +0x4: cleared by the constructor; no reader of this dword was found */
    uint8_t bytes08[0x80];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CMagicSpellSideBarInfo) == CMagicSpellSideBarInfo::kSize, "CMagicSpellSideBarInfo: size");
static_assert(offsetof(CMagicSpellSideBarInfo, field04) == 0x4, "CMagicSpellSideBarInfo::field04");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a9330) and the slot 1 size function (0x004a9350). */
void S4R_CMagicSpellSideBarInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CMagicSpellSideBarInfo_GetSize(game::info::CMagicSpellSideBarInfo *self);

#endif
