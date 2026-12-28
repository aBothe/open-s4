/* CConfigManager_Wave11.hpp - the BaseLib configuration manager's lifetime functions of S4_Main.exe (sweep 11): the
   construction that GetConfig (0x5994E0) builds and the deletion of the singleton CConfigManager::Manager(). Global scope,
   like the other S4R_CConfigManager_* entries in CConfigManager.hpp. */
#ifndef S4R_CONFIG_CCONFIGMANAGER_WAVE11_HPP
#define S4R_CONFIG_CCONFIGMANAGER_WAVE11_HPP

#include "msvc6.h"

/* 0x5993B0 (cdecl, no argument; ret 0; exception frame with handler 0x5C048E; returns eax = the new object): BaseLib configuration manager, built by GetConfig (0x5994E0). */
void *CC_CDECL S4R_CConfigManager_Create_5993B0();

/* 0x599610 (cdecl, no argument; ret 0): if CConfigManager::Manager() (0xA32B6C) is set, calls its vtable slot 0 with 1 (deleting), clears the pointer, sets the flag at 0xA32B70. */
void CC_CDECL S4R_CConfigManager_DeleteManager_599610();

#endif
