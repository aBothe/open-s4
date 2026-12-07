/*
 * ScriptFileChecks.cpp - LuaCheckFile, the script's file check of the installation (0x4E1720)
 */
#include "s4.h"
#include "game/script/ScriptFileChecks.hpp"

#define g_fileCheckResult   GAME_VAR(uint8_t, 0x007B89E6)  /* AND of all checks; cleared by an invalid call */
#define g_fileCheckMask     GAME_VAR(int, 0x007B89E8)      /* flags every check starts with */
#define lua_getparam        ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_isstring        ((int (CC_CDECL *)(int))0x005A3A10)
#define lua_tostring        ((const char *(CC_CDECL *)(int))0x005A3AA0)
#define lua_isnumber        ((int (CC_CDECL *)(int))0x005A39D0)
#define lua_tonumber        ((double (CC_CDECL *)(int))0x005A3A50)
#define FUN_004e13e0_CheckFile ((bool (CC_CDECL *)(const char *, int))0x004E13E0) /* original: the file check itself */
#define BBSupportTracePrintF   ((void (CC_CDECL *)(int, const char *, ...))IAT_PTR(0x005C1064))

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
        bool ok = FUN_004e13e0_CheckFile(name, g_fileCheckMask | flags);
        g_fileCheckResult &= (uint8_t)ok;
        return;
    }
    BBSupportTracePrintF(1, "LuaCheckFile(): Invalid parameter!");
    g_fileCheckResult = 0;
}

}
