/* MapAccess.dll (__stdcall), through the game's import slots. */
#ifndef S4R_MAPACCESS_IMPORTS_H
#define S4R_MAPACCESS_IMPORTS_H

#include "msvc6.h"

#define MA_OpenMapFile          ((void (CC_STDCALL *)(const wchar_t *, int *, int *, int))IAT_PTR(EXE_ADDRESS(0x005C179C)))
#define MA_CloseMapFile         ((void (CC_STDCALL *)(void))IAT_PTR(EXE_ADDRESS(0x005C17A4)))
#define MA_GetDataChecksums     ((void (CC_STDCALL *)(int *, int *))IAT_PTR(EXE_ADDRESS(0x005C17BC)))
#define MA_IsCampaignMap        ((void (CC_STDCALL *)(int *))IAT_PTR(EXE_ADDRESS(0x005C17B8)))
#define MA_IsEditorMap          ((void (CC_STDCALL *)(int *))IAT_PTR(EXE_ADDRESS(0x005C17AC)))
#define MA_GetMapProperty       ((void (CC_STDCALL *)(int, int *))IAT_PTR(EXE_ADDRESS(0x005C17B4)))
#define MA_GetMapData           ((void (CC_STDCALL *)(int *, int *, int *, int *, int *))IAT_PTR(EXE_ADDRESS(0x005C17C8)))
#define MA_GetDescriptionText   ((void (CC_STDCALL *)(int, wchar_t **))IAT_PTR(EXE_ADDRESS(0x005C17B0)))
#define MA_GetNumberOfSetups    ((void (CC_STDCALL *)(int *))IAT_PTR(EXE_ADDRESS(0x005C17C0)))
#define MA_GetNumberOfPlayers   ((void (CC_STDCALL *)(int *))IAT_PTR(EXE_ADDRESS(0x005C17A0)))
#define MA_GetPlayerData        ((void (CC_STDCALL *)(int, int, int *, int *, int *, wchar_t **, wchar_t **, int *, int *, int *))IAT_PTR(EXE_ADDRESS(0x005C17A8)))
#define MA_GetPreviewMapRawData ((void (CC_STDCALL *)(int *, int *, VARIANT *))IAT_PTR(EXE_ADDRESS(0x005C17C4)))

#endif
