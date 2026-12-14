/**
 * @file ScriptLoader.cpp
 * @brief free functions of the script code (namespace game::script)
 * @details
 *   the Lua state of the scripts: LuaHolderCreate (0x47F060: opens the Lua core and stores its state), LuaHolderDestroy (0x47F0A0), RunScriptFile (0x47F0C0: runs a script file object), LoadScriptFile (0x47F120: reads a file with the rebuilt CFileEx and runs its text; a CBBFileException means not loaded), SetGlobalValue (0x47F600: a global number from its two words). The Lua core (0x5A4560, 0x5A6990, 0x5A5AE0, 0x5A4170, 0x5A4680, 0x5A75A0, 0x5A3C00, 0x5A38B0) stays original. Checked: a normal start and Dark Mission 1 (726 hooks, no errors).
 */

/*
 * ScriptLoader.cpp - the Lua state of the game's scripts: opening and closing it, the global numbers, loading and
 * running script files
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/script/ScriptLoader.hpp"
#include "io/CFileEx.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/IScriptFile.hpp"
#include "game/script/SLuaHolder.hpp"

using msvc6::CatchTypeFrame;

#define g_luaState          GAME_VAR(void *, 0x00A340E4)                                  /* the current Lua state */
#define LuaSetupOpen        ((void (CC_CDECL *)(void))0x005A4560)                         /* the Lua core's setup */
#define LuaSetupLibs        ((void (CC_CDECL *)(void))0x005A6990)
#define LuaSetupTags        ((void (CC_CDECL *)(void))0x005A5AE0)
#define LuaSetupDebug       ((void (CC_CDECL *)(int))0x005A4170)
#define LuaClose            ((void (CC_CDECL *)(void))0x005A4680)
#define LuaDoBuffer         ((int (CC_CDECL *)(const void *, unsigned, const char *))0x005A75A0)
#define LuaPushNumber       ((void (CC_CDECL *)(double))0x005A3C00)
#define LuaSetGlobal        ((void (CC_CDECL *)(const char *))0x005A38B0)

namespace game::script {

/* 0x47f060 */
SLuaHolder *CC_THISCALL S4R_LuaHolderCreate(SLuaHolder *holder)
{
    g_luaState = NULL;
    LuaSetupOpen();
    LuaSetupLibs();
    LuaSetupTags();
    LuaSetupDebug(1);
    holder->L = g_luaState;
    return holder;
}

/* 0x47f0a0 */
void CC_THISCALL S4R_LuaHolderDestroy(SLuaHolder *holder)
{
    g_luaState = holder->L;
    LuaClose();
    g_luaState = NULL;
}

/* 0x47f0c0: the original asks the object for its text and size and then passes the text to the Lua core; the rebuild
 * calls the same two members (the implementations ignore the argument the original pushes) */
bool CC_THISCALL S4R_RunScriptFile(SLuaHolder *holder, IScriptFile *file)
{
    g_luaState = holder->L;
    if (!file->Data())
        return false;
    unsigned size = file->Size();
    const void *text = file->Data();
    return LuaDoBuffer(text, size, NULL) == 0;
}

/* reads the file's text into *buf (size *size) inside the typed catch: a CBBFileException means it cannot be read */
static bool __attribute__((noinline)) ReadScriptFile(io::CFileEx *f, const char *name, char **buf, unsigned *size)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(f), name, 6, false, FILEEX_H, 0x5C);
        *size = (unsigned)S4R_CFileEx_GetSize(f);
        if (*size > 0) {
            *buf = util::NewBytes<char>(*size + 8);
            S4R_CFileEx_Read(FileEx_Base(f), *buf, 1, *size, FILEEX_H, 0x6E);
        }
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* the whole file `name` as script text: *buf (game_new, the caller frees it with game_delete) and *size. False when the
 * file cannot be opened or read: the original's CStdScriptFile (0x4878D0) and its CBBFileException are caught here */
bool S4R_ReadScriptText(const char *name, char **buf, unsigned *size)
{
    *buf = NULL;
    *size = 0;
    io::CFileEx f;
    FileEx_Construct(&f);
    bool ok = ReadScriptFile(&f, name, buf, size);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    FileEx_Destruct(&f);
    if (!ok && *buf) {
        game_delete(*buf);
        *buf = NULL;
    }
    return ok;
}

/* 0x47f120 */
bool CC_THISCALL S4R_LoadScriptFile(SLuaHolder *holder, const char *name)
{
    if (!name || name[0] == 0)
        return false;
    g_luaState = holder->L;

    io::CFileEx f;
    FileEx_Construct(&f);
    char *buf = NULL;
    unsigned size = 0;
    bool ok = ReadScriptFile(&f, name, &buf, &size);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    FileEx_Destruct(&f);

    if (buf) {
        if (ok)
            ok = LuaDoBuffer(buf, size, NULL) == 0;
        game_delete(buf);
    }
    return ok;
}

/* 0x47f600 */
void CC_THISCALL S4R_SetGlobalValue(SLuaHolder *holder, const char *name, unsigned lo, unsigned hi)
{
    if (!name)
        return;
    g_luaState = holder->L;
    union {
        double   d;
        unsigned w[2];
    } value;
    value.w[0] = lo;
    value.w[1] = hi;
    LuaPushNumber(value.d);
    LuaSetGlobal(name);
}

}