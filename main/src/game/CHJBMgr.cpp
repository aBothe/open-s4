/**
 * @file CHJBMgr.cpp
 * @brief CHJBMgr
 * @details
 *   CHJBMgr (0x72C408): the "!hjb" cheat of a game and the check of its data file
 *   Typing `!hjb` in the chat of Romans 1 runs it without trouble; its effect needs the name `Jodwein` and was not exercised.
 */

/*
 * CHJBMgr.cpp - CHJBMgr (0x72C408): the "!hjb" cheat of a game and the check of its data file
 */
#include "s4.h"
#include "resources/CGfxManager.hpp"
#include "io/CFile.hpp"
#include "io/CFileSystem.hpp"
#include "game/CTextMsgHandler.hpp"
using io::CFile;
using msvc6::CatchAllFrame;
#include "game/CHJBMgr.hpp"
#include "util/Adler32.hpp"
#include "game/CPlayerManager.hpp"
#include "game/net/CNetGame.hpp"
using game::CHJBMgr;

#define g_hjbEnabled   GAME_VAR(int, 0x00629BC4) /* -1 not yet asked, else 0 / 1 */
#define g_hjb629BC8    GAME_VAR(int, 0x00629BC8) /* -1 after Reset, 0 after Activate */
#define g_hjbActive    GAME_VAR(int, 0x0072C41C) /* the player the cheat is on for, 0 none */
#define g_flagA329F5   GAME_VAR(uint8_t, 0x00A329F5)

static_assert(offsetof(CHJBMgr, votes) == 8, "CHJBMgr layout");

/* 0x44E0D0 */
CHJBMgr *CHJBMgr::Construct()
{
    vtable         = (const void *)0x005C7580;
    g_hjbActive    = 0;
    g_hjb629BC8    = -1;
    asker          = 0;
    __builtin_memset(votes, 0, sizeof votes);
    return this;
}

/* 0x44DE10: the first time the graphics file 0x19 of the cheat is loaded; Enabled when that worked */
bool CHJBMgr::Enabled()
{
    int c = g_hjbEnabled;
    if (c < 0) {
        bool ok = false;
        if (resources::CGfxManager::Current())
            ok = resources::CGfxManager::Current()->EnableGfxFile(0x19, 0, true, 0x3A);
        c            = ok ? 1 : 0;
        g_hjbEnabled = c;
        if (ok)
            g_flagA329F5 = 1;
    }
    return c > 0;
}

/* 0x44DE60 (ret 4) */
bool CHJBMgr::IsCommand(const char *text)
{
    return text && text[0] == '!' && text[1] == 'h' && text[2] == 'j' && text[3] == 'b' && text[4] == 0;
}

/* 0x44DE90 (ret 4): the name L"Jodwein" */
bool CHJBMgr::IsSecretName(const msvc6::MsvcWString *name)
{
    const wchar_t *secret = (const wchar_t *)0x00629BD0;
    unsigned       n      = 0;
    while (secret[n])
        n++;
    if (name->len != n) /* std::wstring ==: the same length and characters */
        return false;
    const wchar_t *text = name->CStr();
    for (unsigned k = 0; k < n; k++)
        if (text[k] != secret[k])
            return false;
    return true;
}

/* 0x44DF70 (ret 4) */
void CHJBMgr::Ask(int player)
{
    if (player < 1 || player > 8 || g_hjbActive != 0)
        return;
    __builtin_memset(votes, 0, sizeof votes);
    asker           = player;
    int local       = ::game::CPlayerManager::LocalPlayer();
    bool enabled    = Enabled();
    game::net::CNetGame::Current()->SendNetMessage(0x13BC, enabled ? 1 : 0, 0, local);
}

/* 0x44E130 (ret 4) */
void CHJBMgr::Activate(int player)
{
    if (player < 1 || player > 8 || g_hjbActive != 0)
        return;
    g_hjbActive = player;
    g_hjb629BC8 = 0;
    Enabled();
}

/* 0x44DFD0 (ret 8): everyone who is not a computer must say yes; one no ends it */
void CHJBMgr::Answer(int player, bool yes)
{
    if (player < 1 || player > 8 || g_hjbActive != 0 || asker == 0)
        return;
    if (yes) {
        votes[player] = 1;
        for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
            if (!votes[p] && game::CPlayerManager::Info(p).type != 2 && game::CPlayerManager::Info(p).type != 3)
                return;
        }
        CTextMsgHandler::ShowText("Attention! Beware of HJB...", g_hjbActive - 1, 0, 0, 1);
        Activate(asker);
    } else {
        CTextMsgHandler::ShowText("Ups! There will be no HJB in this game...", -1, 0, 0, 1);
    }
    asker = 0;
    __builtin_memset(votes, 0, sizeof votes);
}

/* 0x44E0B0 */
void CHJBMgr::Reset()
{
    g_hjb629BC8 = -1;
    g_hjbActive = 0;
    asker       = 0;
    __builtin_memset(votes, 0, sizeof votes);
}

/* 0x44E100 */
bool CHJBMgr::Validate()
{
    if (!Enabled()) {
        CHJBMgr::CheatsAllowed() = 0;
        return false;
    }
    bool ok         = CheckDataFile();
    CHJBMgr::CheatsAllowed() = ok ? 1 : -1;
    return ok;
}

/* 0x44E160: the file HJB2001.dat (found through the game's file system object, slot 2) is read for 0x4000
   bytes from offset 0x400000 and must have the Adler-32 0xB2E8003A. Any file error means no. */
bool CHJBMgr::CheckDataFile()
{
    char name[12];
    __builtin_memcpy(name, (const void *)0x00629C60, 12); /* "HJB2001.dat" */
    msvc6::MsvcString found;
    found.allocator = 0;
    found.ptr       = NULL;
    found.len       = 0;
    found.res       = 0;
    io::CFileSystem *fs = ::io::CFileSystem::Current();
    fs->FindFile(&found, name, 0x100010);
    if (found.len == 0) {
        found.Free();
        return false;
    }
    char *buf = (char *)operator new(0x4000);
    __builtin_memset(buf, 0, 0x4000);
    bool ok = true;

    CFile f;
    f.vptr = VTBL_IFile_base;
    f.name.Init("test");
    f.delimiters.InitEmpty();
    f.field2c = 0;
    f.vptr    = VTBL_CFile;
    f.field14 = 1;
    f.delimiters.Assign((const char *)0x00626684); /* " /\n\r\t" */
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        S4R_CFile_OpenC(&f, found.CStr(), 6, FILE_H, 0);
        S4R_CFile_Seek(&f, 0x400000, 0, FILE_H, 0);
        S4R_CFile_Read(&f, buf, 1, 0x4000, FILE_H, 0);
        S4R_CFile_Close(&f, FILE_H, 0);
        if (util::Adler32(buf, 0x4000, 1) != 0xB2E8003Au)
            ok = false;
        CatchAll_End(frame);
    } else {
        ok = false;
    }
    f.vptr = VTBL_CFile;
    S4R_CFile_Close(&f, FILE_H, 0);
    f.delimiters.Free();
    f.name.Free();
    operator delete(buf);
    found.Free();
    return ok;
}

bool CC_THISCALL S4R_CHJBMgr_Enabled(CHJBMgr *self) { return self->Enabled(); }
bool CC_THISCALL S4R_CHJBMgr_IsCommand(CHJBMgr *self, const char *text) { return self->IsCommand(text); }
bool CC_THISCALL S4R_CHJBMgr_IsSecretName(CHJBMgr *self, const msvc6::MsvcWString *name) { return self->IsSecretName(name); }
void CC_THISCALL S4R_CHJBMgr_Ask(CHJBMgr *self, int player) { self->Ask(player); }
void CC_THISCALL S4R_CHJBMgr_Answer(CHJBMgr *self, int player, int yes) { self->Answer(player, yes != 0); }
void CC_THISCALL S4R_CHJBMgr_Reset(CHJBMgr *self) { self->Reset(); }
bool CC_THISCALL S4R_CHJBMgr_Validate(CHJBMgr *self) { return self->Validate(); }
void CC_THISCALL S4R_CHJBMgr_Activate(CHJBMgr *self, int player) { self->Activate(player); }
bool CC_THISCALL S4R_CHJBMgr_CheckDataFile(CHJBMgr *self) { return self->CheckDataFile(); }
CHJBMgr *CC_THISCALL S4R_CHJBMgr_Construct(CHJBMgr *self) { return self->Construct(); }

/* 0x44E3C0 (cdecl, no arguments; ret 0; returns eax): the static initializer of the CHJBMgr object (0x72C408). The original sets
   ecx to the object and jumps to the constructor 0x44E0D0, so the constructor's result (this) is the result. */
CHJBMgr *CC_CDECL S4R_CHJBMgr_StaticInit()
{
    CHJBMgr *const result = CHJBMgr::Instance().Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}
