/* EconomyAI.dll and S4_BBGCClient.dll functions, through the DLL's own imports (main/imports). */
#ifndef S4R_GAME_DLL_IMPORTS_H
#define S4R_GAME_DLL_IMPORTS_H

#include "msvc6.h"

S4R_IMPORT_SLOT(economyai_CreateEcoSectorAI);
S4R_IMPORT_SLOT(bbgc_CreateBBGCClient);

#define economyai_CreateEcoSectorAI              ((void*(CC_STDCALL*)(void*))s4r_slot_economyai_CreateEcoSectorAI)
/* IS4BBGCClient::CreateBBGCClient (stdcall, no argument) */
#define bbgc_CreateBBGCClient                    ((void*(CC_STDCALL*)(void))s4r_slot_bbgc_CreateBBGCClient)

#endif /* S4R_GAME_DLL_IMPORTS_H */
