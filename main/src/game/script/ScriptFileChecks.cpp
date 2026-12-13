/**
 * @file ScriptFileChecks.cpp
 * @brief free functions of the script code (namespace game::script)
 * @details
 *   LuaCheckFile (0x4E1720): the file name (and the optional flags, added to the mask 0x7B89E8) is checked with the original file check 0x4E13E0; the result is ANDed into the check flag 0x7B89E6, an invalid call clears it and traces "LuaCheckFile(): Invalid parameter!". CheckFiles (0x4E17D0) and the installation check that calls them are not rebuilt yet. Not exercised: a normal start does not call it (the installation script was not found).
 *
 *   `src/game/script/ScriptFileChecks.cpp` (LuaCheckFiles, 0x4E17D0)
 *   LuaCheckFiles(format, from, to [, flags]): for every i from `from` to `to` the name format(i) (snprintf, 0x1FF bytes) goes through the file check core (0x4E13E0, rebuilt); the result is ANDed into 0x7B89E6. A missing or non-number argument (the flags: 0 when missing) or an empty format traces "LuaCheckFiles(): Invalid parameter!"; from > to is silently accepted (as the original). The installation check 0x4E1920 that calls it is not rebuilt yet. Not exercised: the normal start does not run the installation script.
 */

/*
 * ScriptFileChecks.cpp - LuaCheckFile, the script's file check of the installation (0x4E1720)
 */
#include "s4.h"
#include "game/script/ScriptFileChecks.hpp"
#include "io/FileLookup.hpp"

#define g_fileCheckResult   GAME_VAR(uint8_t, 0x007B89E6)  /* AND of all checks; cleared by an invalid call */
#define g_fileCheckMask     GAME_VAR(int, 0x007B89E8)      /* flags every check starts with */
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_isstring        ((int (CC_CDECL *)(int))0x005A3A10)
#define lua_tostring        ((const char *(CC_CDECL *)(int))0x005A3AA0)
#define lua_isnumber        ((int (CC_CDECL *)(int))0x005A39D0)
#define lua_tonumber        ((double (CC_CDECL *)(int))0x005A3A50)

#define BBSupportTracePrintF   ((void (CC_CDECL *)(int, const char *, ...))IAT_PTR(0x005C1064))
#define FUN_snprintf_MSVCRT    ((int (CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x005C1770))

namespace game::script {

/* 0x4e1720 */
void CC_CDECL S4R_LuaCheckFile()
{
    int nameObj = lua_getparam(1);
    const char *name = lua_isstring(nameObj) ? lua_tostring(nameObj) : NULL;

    /* the optional flags: -1 for a value that is not a number, 0 when absent */
    int flags = 0;
    int flagObj = lua_getparam(2);
    if (flagObj)
        flags = lua_isnumber(flagObj) ? (int)lua_tonumber(flagObj) : -1;

    if (name && name[0] && flags >= 0) {
        bool ok = S4R_CheckFileCore(name, g_fileCheckMask | flags);
        g_fileCheckResult &= (uint8_t)ok;
        return;
    }
    BBSupportTracePrintF(1, "LuaCheckFile(): Invalid parameter!");
    g_fileCheckResult = 0;
}

}


/* 0x4e13e0: the rules of the flags as the original applies them, in the same order. The lookup's third argument
 * (a byte the caller does not pass) is read by the original from its out pointer; the rebuild passes the same
 * two arguments, so it reads the same byte. */
bool CC_CDECL S4R_CheckFileCore(const char *name, int flags)
{
    io::SFileLookup info = {0, 0};
    bool exists = io::S4R_FindFile(name, &info);

    if (flags & 0x10000) {
        if (exists)
            BBSupportTracePrintF(1, "File should not exist: %s!", name);
        return !exists;
    }
    if (!exists) {
        if (flags & 0x40000)
            return true;
        BBSupportTracePrintF(1, "File not found: %s!", name);
        return false;
    }

    bool ok = true;
    if (info.size == 0) {
        BBSupportTracePrintF(1, "File is empty: %s!", name);
        ok = false;
    }
    uint32_t inside = info.library & 0xFF;
    uint32_t outside = (info.library >> 8) & 0xFF;
    /* bug of the original kept: the two bytes are combined with a bitwise AND (test al, ah), not as two tests */
    if (inside & outside) {
        BBSupportTracePrintF(1, "File exists inside and outside of file library: %s!", name);
        ok = false;
    }
    if ((flags & 0x20000) && outside) {
        BBSupportTracePrintF(1, "File exists inside file library: %s!", name);
        ok = false;
    }
    if ((flags & 0x80000) && inside) {
        BBSupportTracePrintF(1, "File should not be outside of file library in production builds: %s!", name);
        ok = false;
    }
    return ok;
}

namespace game::script {

/* the number argument `index`: a missing or non-number value gives -1 (the flags argument gives 0 when missing) */
static int NumberArgument(int index, int missing)
{
    int obj = lua_getparam(index);
    if (!obj)
        return missing;
    if (!lua_isnumber(obj))
        return -1;
    return (int)lua_tonumber(obj);
}

/* 0x4e17d0 */
void CC_CDECL S4R_LuaCheckFiles()
{
    int formatObj = lua_getparam(1);
    const char *format = lua_isstring(formatObj) ? lua_tostring(formatObj) : NULL;
    int from = NumberArgument(2, -1);
    int to = NumberArgument(3, -1);
    int flags = NumberArgument(4, 0);

    if (!format || format[0] == 0 || from < 0 || to < 0 || flags < 0) {
        BBSupportTracePrintF(1, "LuaCheckFiles(): Invalid parameter!");
        g_fileCheckResult = 0;
        return;
    }
    for (int i = from; i <= to; i++) {
        char name[0x200];
        FUN_snprintf_MSVCRT(name, 0x1FF, format, i);
        bool ok = S4R_CheckFileCore(name, g_fileCheckMask | flags);
        g_fileCheckResult &= (uint8_t)ok;
        if (i == to)
            break;
    }
}

}