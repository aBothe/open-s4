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
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "resources/CGfxManager.hpp"
#include "io/CFile.hpp"
#include "io/CFileSystem.hpp"
#include "game/CTextMsgHandler.hpp"
using io::CFile;
using msvc6::CatchAllFrame;
#include "game/cheats/CHJBMgr.hpp"
#include "util/Adler32.hpp"
#include "game/CPlayerManager.hpp"
#include "game/net/CNetGame.hpp"
using game::cheats::CHJBMgr;


static_assert(offsetof(CHJBMgr, asker) == 4 && offsetof(CHJBMgr, votes) == 8 && sizeof(CHJBMgr) == 0x14, "CHJBMgr layout");

/* 0x44E0D0 */
CHJBMgr::CHJBMgr()
{
    ActivePlayer() = 0;
    ResetFlag()    = -1;
    asker          = 0;
    __builtin_memset(votes, 0, sizeof votes);
}

/* 0x44DE10: the first time the graphics file 0x19 of the cheat is loaded; Enabled when that worked */
bool CHJBMgr::Enabled()
{
    int c = EnabledCache();
    if (c < 0) {
        bool ok = false;
        if (resources::CGfxManager::Current())
            ok = resources::CGfxManager::Current()->EnableGfxFile(0x19, 0, true, 0x3A);
        c              = ok ? 1 : 0;
        EnabledCache() = c;
        if (ok)
            ::resources::CGfxManager::LoadFile25() = 1;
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
    const wchar_t *secret = L"Jodwein";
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
    if (player < 1 || player > 8 || ActivePlayer() != 0)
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
    if (player < 1 || player > 8 || ActivePlayer() != 0)
        return;
    ActivePlayer() = player;
    ResetFlag()    = 0;
    Enabled();
}

/* 0x44DFD0 (ret 8): everyone who is not a computer must say yes; one no ends it */
void CHJBMgr::Answer(int player, bool yes)
{
    if (player < 1 || player > 8 || ActivePlayer() != 0 || asker == 0)
        return;
    if (yes) {
        votes[player] = 1;
        for (int p = 1; p <= game::CPlayerManager::NumPlayers(); p++) {
            if (!votes[p] && game::CPlayerManager::Info(p).type != 2 && game::CPlayerManager::Info(p).type != 3)
                return;
        }
        CTextMsgHandler::ShowText("Attention! Beware of HJB...", ActivePlayer() - 1, 0, 0, 1);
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
    ResetFlag()    = -1;
    ActivePlayer() = 0;
    asker          = 0;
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
    msvc6::MsvcString found;
    found.allocator = 0;
    found.ptr       = NULL;
    found.len       = 0;
    found.res       = 0;
    io::CFileSystem *fs = ::io::CFileSystem::Current();
    fs->FindFile(&found, "HJB2001.dat", 0x100010);
    if (found.len == 0) {
        found.Free();
        return false;
    }
    char *buf = (char *)operator new(0x4000);
    __builtin_memset(buf, 0, 0x4000);
    bool ok = true;

    {
        CFile f;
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
    }
    operator delete(buf);
    found.Free();
    return ok;
}

/* the thunks call the class's own method: the original slot bodies */
bool CC_THISCALL S4R_CHJBMgr_Enabled(CHJBMgr *self)
{
    const bool enabled = self->CHJBMgr::Enabled();
    S4R_NO_TAIL_JUMP();
    return enabled;
}

bool CC_THISCALL S4R_CHJBMgr_IsCommand(CHJBMgr *self, const char *text)
{
    const bool isCommand = self->CHJBMgr::IsCommand(text);
    S4R_NO_TAIL_JUMP();
    return isCommand;
}

bool CC_THISCALL S4R_CHJBMgr_IsSecretName(CHJBMgr *self, const msvc6::MsvcWString *name)
{
    const bool isSecretName = self->CHJBMgr::IsSecretName(name);
    S4R_NO_TAIL_JUMP();
    return isSecretName;
}

void CC_THISCALL S4R_CHJBMgr_Ask(CHJBMgr *self, int player)
{
    self->CHJBMgr::Ask(player);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CHJBMgr_Answer(CHJBMgr *self, int player, int yes)
{
    self->CHJBMgr::Answer(player, yes != 0);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CHJBMgr_Reset(CHJBMgr *self)
{
    self->CHJBMgr::Reset();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CHJBMgr_Validate(CHJBMgr *self)
{
    const bool allowed = self->CHJBMgr::Validate();
    S4R_NO_TAIL_JUMP();
    return allowed;
}

void CC_THISCALL S4R_CHJBMgr_Activate(CHJBMgr *self, int player)
{
    self->Activate(player);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CHJBMgr_CheckDataFile(CHJBMgr *self)
{
    const bool present = self->CheckDataFile();
    S4R_NO_TAIL_JUMP();
    return present;
}

CHJBMgr *CC_THISCALL S4R_CHJBMgr_Construct(CHJBMgr *self)
{
    ::new (self) CHJBMgr;
    return self;
}

/* 0x44E3C0 (cdecl, no arguments; ret 0; returns eax): the static initializer of the CHJBMgr object. The original sets
   ecx to the object and jumps to the constructor 0x44E0D0, so the constructor's result (this) is the result. */
CHJBMgr *CC_CDECL S4R_CHJBMgr_StaticInit()
{
    CHJBMgr &object = CHJBMgr::Instance();
    ::new (&object) CHJBMgr;
    return &object;
}
