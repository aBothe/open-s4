/* game/info/SBuildingMenu.hpp - the record SBuildingMenu (RTTI struct, vtable 0x005d7444; the COL is 0x608590). Only the size
   function of its vtable is rebuilt: slot 0 is the Reset 0x004A95A0 that the info records share (not rebuilt here) and slot 1 is
   GetSize 0x004A9100 (mov eax, 0xAC; ret). The fields are not known yet, so the struct has none. The name follows
   CExtendedMenuInfo::GetSize, the same role in the same table of info records. */
#ifndef S4R_GAME_INFO_SBUILDINGMENU_HPP
#define S4R_GAME_INFO_SBUILDINGMENU_HPP

#include "msvc6.h"

namespace game::info {

struct SBuildingMenu {
    /* The RTTI vtable of the struct (game data, not written here): slot 0 is Reset, slot 1 GetSize. */
    static constexpr uint32_t kVtable = 0x005d7444;
    /* The size of the record: slot 1 returns it (0x004a9100: mov eax, 0xac). */
    static constexpr uint32_t kSize = 0xAC;

    /* 0x004a9100 (virtual slot 1 of SBuildingMenu, thiscall, no arguments; ret 0): the size; it does not read the object. */
    uint32_t GetSize() const;
};

} /* namespace game::info */

/* the hook entry for 0x004a9100 (thiscall: the object in ecx; no stack argument; ret 0) */
uint32_t CC_THISCALL S4R_SBuildingMenu_GetSize(game::info::SBuildingMenu *self);

#endif
