/**
 * @file CRegistry.cpp
 * @brief CRegistry
 * @details
 *   CRegistry (CRegistry.hpp)
 */

/* CRegistry.cpp - CRegistry (CRegistry.hpp) */
#include "s4.h"

#include "addons/CRegistry.hpp"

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
