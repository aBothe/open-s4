/**
 * @file CRegistry.cpp
 * @brief CRegistry
 * @details
 *   CRegistry (CRegistry.hpp)
 */

/* CRegistry.cpp - CRegistry (CRegistry.hpp) */
#include "msvc6.h"

#include "addons/CRegistry.hpp"

/* 0x004F3070 (cdecl, no arguments; ret 0): constructs the global object in place */
void addons::CRegistry::SetVtableOnly()
{
    new (&addons::CRegistry::Object()) addons::CRegistry();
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

bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key)
{
    const bool result = static_cast<CRegistry *>(self)->CRegistry::KeyExists(key);
    S4R_NO_TAIL_JUMP();
    return result;
}
