/* game/info/CAddToolSideBarInfo.hpp - the info record CAddToolSideBarInfo (RTTI), a fixed-address object of S4_Main.exe at 0x00794a10.
   Vtable 0x005d74d4 (the game's: slot 0 Reset 0x4A95A0, slot 1 GetSize 0x004a9410), constructor 0x004a93f0.
   Side bar entry 'add tool'. Registered as the target of a logic command by 0x4ACD70 (thunk 0x4268F0, which passes this record as the first argument to 0x436E20). 0x794A10 is also the end bound of the economy row loop in 0x4BA690. */
#ifndef S4R_CADDTOOLSIDEBARINFO_HPP
#define S4R_CADDTOOLSIDEBARINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoRecord.hpp"

namespace game::info {

class CAddToolSideBarInfo : public CInfoRecord {
public:
    /* The object at 0x00794a10 (a global of the original; the accessor is the only place of its address). */
    static CAddToolSideBarInfo &Instance() { return s_instance; }
    static CAddToolSideBarInfo s_instance; /* 0x794A10 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* The RTTI vtable of the class (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static inline const uint32_t kVtable = 0x005d74d4u;
    /* The size of the record: slot 1 returns it (0x004a9410: mov eax, 0x10). */
    static constexpr uint32_t kSize = 0x10;

    /* The constructor (0x004a93f0): clears the first data dword and stores the vtable at +0. */
    void Construct();

    uint32_t kind;  /* +0x4: cleared by the constructor; named kind as in the sibling records, no writer of a kind was found */
    uint8_t bytes08[0x8];  /* +0x8: not named, no reader of these bytes was found */
};

static_assert(sizeof(CAddToolSideBarInfo) == CAddToolSideBarInfo::kSize, "CAddToolSideBarInfo: size");
static_assert(offsetof(CAddToolSideBarInfo, kind) == 0x4, "CAddToolSideBarInfo::kind");

} /* namespace game::info */

/* Hook entry points: the constructor (0x004a93f0) and the slot 1 size function (0x004a9410). */
void S4R_CAddToolSideBarInfo_Construct(void);  /* no this: the original stores to absolute addresses and is called without an object */
uint32_t CC_THISCALL S4R_CAddToolSideBarInfo_GetSize(game::info::CAddToolSideBarInfo *self);

#endif
