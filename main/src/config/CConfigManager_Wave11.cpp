/* CConfigManager_Wave11.cpp - BaseLib configuration manager lifetime (sweep 11); see CConfigManager_Wave11.hpp */
#include "config/CConfigManager.hpp"
#include "config/CConfigManager_Wave11.hpp"
#include "msvc6.h"

/* 0x5993B0 (cdecl, no argument; ret 0; returns eax = the new object): the manager's construction on its own, the same as the
   one GetConfig (0x5994E0) inlines */
void *CC_CDECL S4R_CConfigManager_Create_5993B0()
{
    return config::CConfigManager::Create();
}

/* 0x599610 (cdecl, no argument; ret 0): if CConfigManager::Manager() (0xA32B6C) is set, deletes it (slot 0 with 1), clears the pointer, sets the flag at 0xA32B70. */
void CC_CDECL S4R_CConfigManager_DeleteManager_599610()
{
    [[maybe_unused]] static uint8_t deleted; /* 0xA32B70, only written */
    if (config::CConfigManager *const manager = config::CConfigManager::Manager()) {
        manager->DeletingDtor(1);
        config::CConfigManager::Manager() = nullptr;
    }
    deleted = 1;
}
