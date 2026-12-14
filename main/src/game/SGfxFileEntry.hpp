/* game/SGfxFileEntry.hpp - SGfxFileEntry */
#ifndef S4R_GAME_SGFXFILEENTRY_HPP
#define S4R_GAME_SGFXFILEENTRY_HPP

#include "msvc6.h"

struct SGfxFileEntry {      /* the table at 0x5DBA40: ends with a negative number */
    int index;
    int pad;
    int flags;
};

#endif
