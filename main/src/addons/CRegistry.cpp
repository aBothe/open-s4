/**
 * @file CRegistry.cpp
 * @brief CRegistry
 * @details
 *   CRegistry (CRegistry.hpp)
 */

/* CRegistry.cpp - CRegistry (CRegistry.hpp) */
#include "s4.h"

#include "StoreVtable.hpp"
#include "addons/CRegistry.hpp"

/* 0x004F3070 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void addons::CRegistry::SetVtableOnly()
{
    StoreVtable(reinterpret_cast<void *>(addons::CRegistry::kInstance), reinterpret_cast<const void *>(addons::CRegistry::kVtable));
}

void CC_CDECL S4R_CRegistry_SetVtableOnly()
{
    addons::CRegistry::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

using addons::CRegistry;

/* 0x4f3020 - CRegistry::KeyExists(key): can HKLM\key be opened for reading? */
bool CRegistry::KeyExists(const char *key)
{
    HKEY hKey;
    if (!key || !*key)
        return false;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;
    RegCloseKey(hKey);
    return true;
}

bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key) { return ((CRegistry *)self)->KeyExists(key); }
