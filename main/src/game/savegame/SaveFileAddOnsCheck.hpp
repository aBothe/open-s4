/* game/savegame/SaveFileAddOnsCheck.hpp - the add-on check of a save file by its name (0x4E6750) */
#ifndef S4R_SAVEFILEADDONSCHECK_HPP
#define S4R_SAVEFILEADDONSCHECK_HPP

#include "msvc6.h"

/* 0x4E6750 (cdecl, two arguments, plain ret; returns al): opens "Save\" + name as a map file (io::CMapFile, read, no check)
 * and returns S4R_MapAddOnsAvailable on it with the header; false when the name is null or when an exception is caught */
bool CC_CDECL S4R_CheckSaveFileAddOns(const char *name, void *header);

#endif
