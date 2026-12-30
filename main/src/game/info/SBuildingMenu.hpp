/* game/info/SBuildingMenu.hpp - the record SBuildingMenu (a CInfoExchange record; RTTI struct, vtable 0x005d7444 in the exe; the COL is 0x608590; object at 0x00793FA8,
   size 0xAC). The constructor 0x004A90E0 (Construct, hooked; the CRT's static initializer calls it through the thunk 0x004A90D0) and
   the size function, vtable slot 1 GetSize 0x004A9100 (mov eax, 0xAC; ret), are rebuilt. Slot 0 is CInfoExchange::Reset (0x4A95A0).
   Only the vtable pointer, +0x04 and the rest of the record are named; the rest is not decoded. The name follows
   CExtendedMenuInfo::GetSize, the same role in the same table of info records. */
#ifndef S4R_GAME_INFO_SBUILDINGMENU_HPP
#define S4R_GAME_INFO_SBUILDINGMENU_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class SBuildingMenu final : public CInfoExchange {
public:
    /* The size of the record: slot 1 returns it (0x004a9100: mov eax, 0xac). */
    static constexpr uint32_t kSize = 0xAC;
    /* the type id of this record (virtual slot 2 of the base; replaces the RTTI cast of the original) */
    static constexpr uint32_t kTypeId = 36;
    /* the DLL storage of the object: Instance() reads it, ConstructInstance() constructs it */
    alignas(4) static uint8_t s_storage[kSize];

    /* The object of the original: the global at 0x00793FA8. */
    static SBuildingMenu &Instance() { return *reinterpret_cast<SBuildingMenu *>(s_storage); }
    /* constructs the object in place (the start-up list runs it once); the vptr is the class's own */
    static void ConstructInstance();

    /* 0x004a90E0 (no arguments; ret): the constructor, clear +0x04 (the original then stores its vtable). Its CRT
       static-initializer thunk is 0x004A90D0. */
    SBuildingMenu();

    /* 0x004a9100 (virtual slot 1, thiscall, no arguments; ret 0): the size; it does not read the object. */
    uint32_t GetSize() override;
    uint32_t TypeId() const override { return kTypeId; }

    /* +0x04: the first data dword, cleared by the constructor (named after that write; its meaning is not known). */
    uint32_t firstDword;
    /* +0x08: the tab byte of the menu record (gActiveMenu minus 0xD60 in CTutorial): 0 to 4 for the in-game dialogs 3..7 */
    uint8_t tab;
    /* +0x09: the flag byte that the dialog 0xB refresh reads (0x793FB1) */
    uint8_t flag09;
    uint8_t pad0A[2];
    /* one row of the record: the key (the key of the row), then two values that the row refresh of dialog 0xB reads */
    struct Row {
        uint32_t key;
        uint32_t value1;
        uint32_t value2;
        uint8_t bytesC[3]; /* +0xC: three bytes of the building type's table entry (written by 0x426710) */
        uint8_t padF;
    };
    static_assert(sizeof(Row) == 0x10, "SBuildingMenu::Row");
    /* +0x0C..0xAC: the ten rows of 16 bytes at 0x793FB4 */
    Row rows[10];
};

static_assert(sizeof(SBuildingMenu) == SBuildingMenu::kSize, "SBuildingMenu is 0xAC bytes");
static_assert(offsetof(SBuildingMenu, firstDword) == 0x04, "SBuildingMenu: +0x04");
static_assert(offsetof(SBuildingMenu, tab) == 0x08, "SBuildingMenu: +0x08");
static_assert(offsetof(SBuildingMenu, rows) == 0x0C, "SBuildingMenu: rows at +0x0C");

} /* namespace game::info */

/* the hook entry for 0x004a90E0 (no arguments; ret; the CRT calls it through the thunk 0x004A90D0) */
void CC_CDECL S4R_SBuildingMenu_Construct();
/* the hook entry for 0x004a9100 (thiscall: the object in ecx; no stack argument; ret 0) */
uint32_t CC_THISCALL S4R_SBuildingMenu_GetSize(game::info::SBuildingMenu *self);

#endif
