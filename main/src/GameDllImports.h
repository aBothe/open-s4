/* EconomyAI.dll and MapGenerator.dll functions, through the game's import slots. */
#ifndef S4R_GAME_DLL_IMPORTS_H
#define S4R_GAME_DLL_IMPORTS_H

#include "msvc6.h"

#define economyai_CreateEcoSectorAI              ((void*(CC_STDCALL*)(void*))IAT_PTR(0x005C1084u))
#define mapgenerator_CreatePreview               ((void(CC_STDCALL*)(void*, void*, int32_t))IAT_PTR(0x005C17D0u))
#define mapgenerator_InitRandomMap               ((void(CC_STDCALL*)(void*, void*))IAT_PTR(0x005C17D4u))
#define mapgenerator_GenerateRandomMap           ((void(CC_STDCALL*)(void*))IAT_PTR(0x005C17D8u))

#endif /* S4R_GAME_DLL_IMPORTS_H */
