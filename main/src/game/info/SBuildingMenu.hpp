/* game/info/SBuildingMenu.hpp - the record SBuildingMenu (RTTI struct, vtable 0x005d7444; the COL is 0x608590; object at 0x00793FA8,
   size 0xAC). The constructor 0x004A90E0 (Construct, hooked; the CRT's static initializer calls it through the thunk 0x004A90D0) and
   the size function, vtable slot 1 GetSize 0x004A9100 (mov eax, 0xAC; ret), are rebuilt. Slot 0 is the Reset 0x004A95A0 that the
   info records share (not rebuilt here). Only the vtable pointer, +0x04 and the rest of the record are named; the rest is not decoded. The name follows
   CExtendedMenuInfo::GetSize, the same role in the same table of info records. */
#ifndef S4R_GAME_INFO_SBUILDINGMENU_HPP
#define S4R_GAME_INFO_SBUILDINGMENU_HPP

#include "msvc6.h"

namespace game::info {

struct SBuildingMenu {
    /* The RTTI vtable of the struct (game data): slot 0 is Reset, slot 1 GetSize. The constructor stores it at +0x00. */
    static constexpr uint32_t kVtable = 0x005d7444;
    /* The size of the record: slot 1 returns it (0x004a9100: mov eax, 0xac). */
    static constexpr uint32_t kSize = 0xAC;

    /* The object of the original: the global at 0x00793FA8. */
    static SBuildingMenu &Instance() { return GAME_VAR(SBuildingMenu, 0x00793FA8); }

    /* 0x004a90E0 (no arguments; ret): the constructor, clear +0x04, then the vtable store at +0x00 (named method, not a C++
       constructor: the object is at a fixed address). Its CRT static-initializer thunk is 0x004A90D0. */
    void Construct();

    /* 0x004a9100 (virtual slot 1 of SBuildingMenu, thiscall, no arguments; ret 0): the size; it does not read the object. */
    uint32_t GetSize() const;

    /* The vtable pointer at +0x00, stored by the constructor. */
    const void *vtable;
    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the rest of the record, not decoded yet. */
    uint8_t reserved[kSize - 8];
};

static_assert(sizeof(SBuildingMenu) == SBuildingMenu::kSize, "SBuildingMenu is 0xAC bytes");
static_assert(offsetof(SBuildingMenu, firstDword) == 0x04, "SBuildingMenu: +0x04");

} /* namespace game::info */

/* the hook entry for 0x004a90E0 (no arguments; ret; the CRT calls it through the thunk 0x004A90D0) */
void CC_CDECL S4R_SBuildingMenu_Construct();
/* the hook entry for 0x004a9100 (thiscall: the object in ecx; no stack argument; ret 0) */
uint32_t CC_THISCALL S4R_SBuildingMenu_GetSize(game::info::SBuildingMenu *self);

#endif
