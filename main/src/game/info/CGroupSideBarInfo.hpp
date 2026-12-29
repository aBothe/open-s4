/* game/info/CGroupSideBarInfo.hpp - the info record CGroupSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794b58.
   Vtable 0x005d74bc (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9390), constructor 0x004a9370.
   Group side bar entry. Registered as the target of a logic command by 0x4ACCB0 (the command function 0x475090 gets this record as its first argument). */
#ifndef S4R_CGROUPSIDEBARINFO_HPP
#define S4R_CGROUPSIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CGroupSideBarInfo : public CInfoRecord {
public:
    /* The object at 0x00794b58 (a global of the original; the accessor is the only place of its address). */
    static CGroupSideBarInfo &Instance() { return s_instance; }
    static CGroupSideBarInfo s_instance; /* 0x794B58 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d74bcu;
    /* The size of the record: slot 1 returns it (0x004a9390: mov eax, 0x2c). */
    static constexpr uint32_t kSize = 0x2c;

    /* The constructor (0x004a9370): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: the record kind the GUI event reads; cleared by the constructor */
    uint8_t bytes08[0x24];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CGroupSideBarInfo) == CGroupSideBarInfo::kSize, "CGroupSideBarInfo: size");
static_assert(offsetof(CGroupSideBarInfo, kind) == 0x4, "CGroupSideBarInfo::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a9370) and the slot 1 size function (0x004a9390). */
void S4R_CGroupSideBarInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CGroupSideBarInfo_GetSize(game::info::CGroupSideBarInfo *self);

#endif
