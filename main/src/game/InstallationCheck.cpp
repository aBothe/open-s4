/*
 * InstallationCheck.cpp - the file checks of the installation (Config\*.cfg and Gfx\*.gfx from the tables)
 */
#include "s4.h"
#include "game/InstallationCheck.hpp"

#define g_configFileTable ((const SConfigFileEntry *)0x005DB980)
#define g_gfxFileTable    ((const SGfxFileEntry *)0x005DBA40)

/* 0x4e14e0 */
bool CC_CDECL S4R_CheckConfigFile(const char *name, int flags)
{
    char file[0x200];
    crt_snprintf(file, 0x1FF, "Config\\%s.cfg", name);
    return S4R_CheckFileCore(file, flags);
}

/* 0x4e1530 */
bool CC_CDECL S4R_CheckGfxFile(int index, int flags)
{
    char file[0x200];
    crt_snprintf(file, 0x1FF, "Gfx\\%i.gfx", index);
    return S4R_CheckFileCore(file, flags) & 1;
}

/* 0x4e1580: the table ends with a null name; a missing table (its first name is null) passes */
bool CC_CDECL S4R_CheckConfigFiles(int flags)
{
    bool ok = true;
    for (const SConfigFileEntry *e = g_configFileTable; e->name; e++)
        ok &= S4R_CheckConfigFile(e->name, e->flags | flags);
    return ok;
}

/* 0x4e15c0: the table ends with a negative number */
bool CC_CDECL S4R_CheckGfxFiles(int flags)
{
    bool ok = true;
    for (const SGfxFileEntry *e = g_gfxFileTable; e->index >= 0; e++)
        ok &= S4R_CheckGfxFile(e->index, e->flags | flags);
    return ok;
}