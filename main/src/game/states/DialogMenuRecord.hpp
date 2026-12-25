/* game/states/DialogMenuRecord.hpp - the menu record of the in-game dialogs 3..7: the global SBuildingMenu object at 0x793FA8
 * (game/info/SBuildingMenu.hpp), whose address is the lParam of the logic event 0x1AC that these procedures send. The procedures
 * write only these fields of the record:
 *   firstDword (+0x04): the size 0x1C, written first by every procedure.
 *   tab (+0x08): the tab byte (gActiveMenu minus 0xD60 in CTutorial), 0 to 4 here.
 *   rows[i].key (+0x0C + 0x10 * i): the key of row i, i = 0..9. The values of the rows are not written here.
 * Inline helpers and constants in game::states::dialogproc; no types. */
#ifndef S4R_GAME_STATES_DIALOGMENURECORD_HPP
#define S4R_GAME_STATES_DIALOGMENURECORD_HPP

#include "s4.h"
#include "game/info/SBuildingMenu.hpp"
#include "game/states/DialogProcHelpers.hpp"

namespace game {
namespace states {
namespace dialogproc {

/* the size word of the record, written as firstDword */
constexpr uint32_t MENU_RECORD_SIZE = 0x1C;
/* the number of row keys of the record */
constexpr unsigned MENU_ROW_COUNT = 10;

/* the record object (the global at 0x793FA8) */
inline ::game::info::SBuildingMenu &MenuRecord()
{
    return ::game::info::SBuildingMenu::Instance();
}

/* writes the record's size, the tab byte and the ten row keys (the values of the rows stay as they are) */
inline void SetMenuRecord(uint8_t tab, const unsigned (&keys)[MENU_ROW_COUNT])
{
    ::game::info::SBuildingMenu &menu = MenuRecord();
    menu.firstDword = MENU_RECORD_SIZE;
    menu.tab = tab;
    for (unsigned row = 0; row < MENU_ROW_COUNT; ++row)
        menu.rows[row].key = keys[row];
}

/* the menu opening of the in-game dialogs 3..7, in the order of the listing: the logic event 0x1CC (lParam 0), the plain event
 * 0x260, the click sound 2, the record, the logic event 0x192 (lParam 0), then the logic event 0x1AC with the record as lParam */
inline void SendMenuOpen(uint8_t tab, const unsigned (&keys)[MENU_ROW_COUNT])
{
    SendLogic(0x1CC, 0, 0);
    SendPlainEvent(EVENT_PLAIN_AFTER_1CC);
    S4R_GuiSound(SOUND_CLICK);
    SetMenuRecord(tab, keys);
    SendLogic(0x192, 0, 0);
    SendLogic(0x1AC, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&MenuRecord())));
}

} // namespace dialogproc
} // namespace states
} // namespace game

#endif
