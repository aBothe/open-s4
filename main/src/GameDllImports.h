/* EconomyAI.dll functions, through the DLL's own imports (main/imports). */
#ifndef S4R_GAME_DLL_IMPORTS_H
#define S4R_GAME_DLL_IMPORTS_H

#include "msvc6.h"

S4R_IMPORT_SLOT(economyai_CreateEcoSectorAI);

#define economyai_CreateEcoSectorAI              ((void*(CC_STDCALL*)(void*))s4r_slot_economyai_CreateEcoSectorAI)

#endif /* S4R_GAME_DLL_IMPORTS_H */
