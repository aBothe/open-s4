/* game/SConfigFileEntry.hpp - SConfigFileEntry */
#ifndef S4R_GAME_SCONFIGFILEENTRY_HPP
#define S4R_GAME_SCONFIGFILEENTRY_HPP

#include "msvc6.h"

/* the file checks of the installation (CheckInstallation, 0x4E1920, is not rebuilt yet). Each table entry gives its
 * name (or number) and the flags it adds to the check's flags. */
struct SConfigFileEntry {   /* the table at 0x5DB980: ends with a null name */
    const char *name;
    int         pad;
    int         flags;
};

#endif
