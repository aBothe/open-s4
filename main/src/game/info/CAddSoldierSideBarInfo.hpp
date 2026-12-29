/* game/info/CAddSoldierSideBarInfo.hpp - the info record CAddSoldierSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x007940f0.
   Vtable 0x005d74c8 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a93d0), constructor 0x004a93b0.
   Side bar entry 'add soldier'. Registered as the target of a logic command by 0x4ACD20 (thunk 0x4268D0, which passes this record as the first argument to 0x41E0B0). */
#ifndef S4R_CADDSOLDIERSIDEBARINFO_HPP
#define S4R_CADDSOLDIERSIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CAddSoldierSideBarInfo : public CInfoRecord {
public:
    /* The object at 0x007940f0 (a global of the original; the accessor is the only place of its address). */
    static CAddSoldierSideBarInfo &Instance() { return s_instance; }
    static CAddSoldierSideBarInfo s_instance; /* 0x7940F0 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d74c8u;
    /* The size of the record: slot 1 returns it (0x004a93d0: mov eax, 0x18). */
    static constexpr uint32_t kSize = 0x18;

    /* The constructor (0x004a93b0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    uint8_t bytes08[0x10];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CAddSoldierSideBarInfo) == CAddSoldierSideBarInfo::kSize, "CAddSoldierSideBarInfo: size");
static_assert(offsetof(CAddSoldierSideBarInfo, kind) == 0x4, "CAddSoldierSideBarInfo::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a93b0) and the slot 1 size function (0x004a93d0). */
void S4R_CAddSoldierSideBarInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CAddSoldierSideBarInfo_GetSize(game::info::CAddSoldierSideBarInfo *self);

#endif
