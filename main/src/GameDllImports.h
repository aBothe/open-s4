/* EconomyAI.dll and MapGenerator.dll functions, through the game's import slots. */
#ifndef S4R_GAME_DLL_IMPORTS_H
#define S4R_GAME_DLL_IMPORTS_H

#include "msvc6.h"

#define economyai_CreateEcoSectorAI              ((void*(CC_STDCALL*)(void*))IAT_PTR(EXE_ADDRESS(0x005C1084)))
#define mapgenerator_CreatePreview               ((void(CC_STDCALL*)(void*, void*, int32_t))IAT_PTR(EXE_ADDRESS(0x005C17D0)))
#define mapgenerator_InitRandomMap               ((void(CC_STDCALL*)(void*, void*))IAT_PTR(EXE_ADDRESS(0x005C17D4)))
#define mapgenerator_GenerateRandomMap           ((void(CC_STDCALL*)(void*))IAT_PTR(EXE_ADDRESS(0x005C17D8)))

#endif /* S4R_GAME_DLL_IMPORTS_H */
