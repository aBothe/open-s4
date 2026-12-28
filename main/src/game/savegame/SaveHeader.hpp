/* game/savegame/SaveHeader.hpp - SaveHeader */
#ifndef S4R_GAME_SAVEGAME_SAVEHEADER_HPP
#define S4R_GAME_SAVEGAME_SAVEHEADER_HPP

#include "msvc6.h"

namespace game::savegame {

/* the header of a map or save game (chunk 0x82), read by S4R_MapAddOnsAvailable; 0x858 bytes */
struct SaveHeader {
    const void *vtable;   /* 0x5D91B0: vfunc 0 reads it from the archive */
    uint32_t    flags;    /* +4: version and the add-ons needed (CExtraCD.cpp) */
    int         campaign; /* +8: 0 = no campaign; 5..10 need the Mission CD */
    int         unk0C;
    int         kind;     /* +0x10: the game kind (game::CGameSettings +0x290) */
    uint8_t     unk14[0x164 - 0x14];
    char        text[0x42C - 0x164]; /* +0x164: the text shown in the list */
    char        subtitle[0x858 - 0x42C]; /* +0x42C: the text the loader keeps for the screen */
};
#define VTBL_SaveHeader ((const void *)EXE_ADDRESS(0x005D91B0))

} /* namespace game::savegame */

#endif
