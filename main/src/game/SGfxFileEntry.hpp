/* game/SGfxFileEntry.hpp - SGfxFileEntry */
#pragma once


struct SGfxFileEntry {      /* the table at 0x5DBA40: ends with a negative number */
    int index;
    int pad;
    int flags;
};
