/**
 * @file InstallationCheck.cpp
 * @brief free functions (namespace game)
 * @details
 *   the file checks of the installation tables: CheckConfigFile (0x4E14E0, Config\<name>.cfg), CheckGfxFile (0x4E1530, Gfx\<i>.gfx), CheckConfigFiles (0x4E1580, table 0x5DB980, ends at a null name), CheckGfxFiles (0x4E15C0, table 0x5DBA40, ends at a negative number). Each uses the file check core (rebuilt). CheckInstallation (0x4E1920), which calls them, is not rebuilt yet. Checked: the build, checkrets, a normal start (the installation check does not run there).
 *
 *   `CheckInstallationScript` (0x4E1600, `src/game/InstallationCheck.cpp`)
 *   the check of Script\Internal\CheckInstallation.txt: the file check core, then (if the file is there) a Lua holder runs the script with the flag constants MUST_NOT_EXIST, NOT_INTERNAL, OPTIONAL, PROD_NOT_EXTERNAL and the functions CheckFile and CheckFiles registered; a failed run traces "Failed to execute script!". The installation check CheckInstallation (0x4E1920, which calls it and the table checks) is not rebuilt yet. Not exercised: the normal start does not run the installation check.
 */

/*
 * InstallationCheck.cpp - the file checks of the installation (Config\*.cfg and Gfx\*.gfx from the tables)
 */
#include "msvc6.h"
#include "game/InstallationCheck.hpp"
#include "game/script/ScriptFileChecks.hpp"
#include "game/script/ScriptLoader.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/CFileCheckState.hpp"
#include "game/InstallationTables.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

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
    for (const SConfigFileEntry *e = game::InstallationTables::ConfigFiles(); e->name; e++)
        ok &= S4R_CheckConfigFile(e->name, e->flags | flags);
    return ok;
}

/* 0x4e15c0: the table ends with a negative number */
bool CC_CDECL S4R_CheckGfxFiles(int flags)
{
    bool ok = true;
    for (const SGfxFileEntry *e = game::InstallationTables::GfxFiles(); e->index >= 0; e++)
        ok &= S4R_CheckGfxFile(e->index, e->flags | flags);
    return ok;
}

/* 0x4e1600 */
bool CC_CDECL S4R_CheckInstallationScript(int flags)
{
    static const char *const script = "Script\\Internal\\CheckInstallation.txt";
    ::game::script::CFileCheckState::Mask() = flags;
    bool ok = S4R_CheckFileCore(script, flags);
    ::game::script::CFileCheckState::Result() = ok;
    if (!ok)
        return ok;

    game::script::SLuaHolder holder;
    game::script::S4R_LuaHolderCreate(&holder);
    /* the flags of the file checks as numbers: 0x10000, 0x20000, 0x40000, 0x80000 */
    game::script::S4R_SetGlobalValue(&holder, "MUST_NOT_EXIST", 0, 0x40F00000);
    game::script::S4R_SetGlobalValue(&holder, "NOT_INTERNAL", 0, 0x41000000);
    game::script::S4R_SetGlobalValue(&holder, "OPTIONAL", 0, 0x41100000);
    game::script::S4R_SetGlobalValue(&holder, "PROD_NOT_EXTERNAL", 0, 0x41200000);
    game::script::S4R_RegisterCFunction(&holder, (void *)game::script::S4R_LuaCheckFile, "CheckFile");
    game::script::S4R_RegisterCFunction(&holder, (void *)game::script::S4R_LuaCheckFiles, "CheckFiles");

    bool ran = game::script::S4R_LoadScriptFile(&holder, script);
    if (!ran)
        BBSupportTracePrintF(1, "Failed to execute script!");
    ::game::script::CFileCheckState::Result() &= (uint8_t)ran;
    game::script::S4R_LuaHolderDestroy(&holder);
    return ::game::script::CFileCheckState::Result() != 0;
}