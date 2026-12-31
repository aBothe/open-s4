/* game/savegame/SaveEntry.hpp - SaveEntry */
#pragma once

#include "msvc6.h"

namespace game::states::menus {

struct SaveEntry {    /* 0x30 bytes */
    msvc6::MsvcString file;  /* "<name>.exe" as found in Save\ */
    msvc6::MsvcString name;  /* the file name up to ".exe": what the list shows and what is loaded */
    msvc6::MsvcString text;  /* the text stored in the save's header */
};

} /* namespace game::states::menus */

void CC_THISCALL  S4R_SaveEntry_dtor(::game::states::menus::SaveEntry *self);                          /* 0x4cb560 */
