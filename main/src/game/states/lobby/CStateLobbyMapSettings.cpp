/**
 * @file CStateLobbyMapSettings.cpp
 * @brief CStateLobbyMapSettings (0x14 bytes; its list entries are CMapEntry, 0x58 bytes each)
 * @details
 *   `src/game/states/lobby/CStateLobbyMapSettings.cpp` (+ `.hpp`)
 *   factory 0x4D18F0, ctor 0x4D1950, deleting dtor 0x4D1D70, dtor 0x4D1D90, Run 0x4D2620, Open 0x4D3190, list clear 0x4D2530, list entry dtor 0x4D2580
 *   The Map Settings screen (reached by Create on the Connect screen): the map list, the game settings controls and the wide game name ("%s's Game" when the name text is "dummy"). HandleEvent 0x4D2690 and the map scanner 0x4D1DF0 (called by the ctor) are not rebuilt; they run as the original.
 *   Run in the game: the screen (Multiplayer, icon c, Create) is byte-identical to the original; the map scanner, HandleEvent and the wide-name path were not checked.
 */

/*
 * CStateLobbyMapSettings.cpp - CStateLobbyMapSettings, the map settings of a multiplayer game. Rebuilt: the factory
 * 0x4D18F0, the ctor 0x4D1950, the deleting dtor 0x4D1D70, the dtor 0x4D1D90, Run 0x4D2620, Open 0x4D3190, the list
 * clear 0x4D2530 and the list entry dtor 0x4D2580 (original addresses).
 * Not rebuilt: HandleEvent 0x4D2690 (the original runs through the vtable) and the map scanner 0x4D1DF0 (called by the
 * ctor at its end; the scanner fills the list; its body is only partly verified).
 * Original code called by address (boundary): the scanner 0x4D1DF0, the net object's deleting dtor (vtable slot 0),
 * the dialog procedure 0x53DC40, the player name copy 0x4BDAE0, the dtor of CGameSettings 0x4EDF10 (through the
 * rebuilt CGameSettings class), and the MSVCRT and MSVCP60 imports through the game's IAT.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CGameSettings.hpp"
#include "config/CConfigManager.hpp"
#include "game/states/lobby/LobbyCommon.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "game/states/lobby/CMapEntry.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"

using ::game::states::CGameState;
using ::game::states::lobby::CMapEntry;
using ::game::states::lobby::CStateLobbyMapSettings;

#define MS_VTABLE           0x005D9640  /* this state's vtable */
#define MS_VTABLE_BASE      0x005D816C  /* CGameState's vtable, set by the dtor at the end */
#define MS_DIALOG_SINGLE    0x12        /* dialog id when the flag is 0 */
#define MS_DIALOG_MULTI     3           /* dialog id when the flag is set */
#define MS_PROC             ((GuiDialogProc)0x0053DC40) /* the dialog procedure (original code, not rebuilt) */
#define MS_TEXT_ID          0x315       /* the text of the default game name: "dummy" or the "%s's Game" format */
#define MS_TEXT_DUMMY       L"dummy"    /* the text is replaced by the format L"%s's Game" when it is "dummy" */
#define MS_TEXT_FORMAT      L"%s's Game"
#define MS_SETTINGS_SIZE    0x4C4       /* CGameSettings object size */
#define MS_LIST_SLOTS       1000        /* the list at 0x7B778C: 1000 pointers */
#define MS_SCAN_MAPS        ((int (CC_THISCALL *)(void *))0x004D1DF0) /* the scanner (original, not rebuilt): fills the list */
#define MS_MBSTOWCS         ((size_t (CC_CDECL *)(wchar_t *, const char *, size_t))IAT_PTR(0x005C1730))
#define MS_WCSCMP           ((int (CC_CDECL *)(const wchar_t *, const wchar_t *))IAT_PTR(0x005C1778))
#define MS_WCSCPY           ((wchar_t *(CC_CDECL *)(wchar_t *, const wchar_t *))IAT_PTR(0x005C1698))
#define MS_SWPRINTF         ((int (CC_CDECL *)(wchar_t *, const wchar_t *, ...))IAT_PTR(0x005C177C))
#define MS_WCSLEN           ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))

#define g_msNetError     GAME_VAR(uint8_t, 0x007B7788)  /* set by the ctor (0); the HandleEvent (original) reads it */
#define g_msArg          GAME_VAR(uint8_t, 0x007B76EC)  /* the flag of the ctor (the low byte) */
#define g_msIsMulti      GAME_VAR(int, 0x007B76F4)      /* 1 when the flag is set ("Multiplayer"), else 0 */
#define g_msSub          GAME_VAR(int, 0x007B7710)      /* 0 (the ctor) */
#define g_msCursor       GAME_VAR(CMapEntry **, 0x007B76F8) /* the list cursor: the start of the list (0x7B778C) */
#define g_msCount        GAME_VAR(int, 0x007B76F0)      /* the number of entries */
#define g_msEntries      ((CMapEntry **)0x007B778C)     /* the list: 1000 pointers */
#define g_msSingleText   (*(msvc6::MsvcString *)0x007B7758) /* "Singleplayer" */
#define g_msMultiText    (*(msvc6::MsvcString *)0x007B7768) /* "Multiplayer" */
#define g_msUserText     (*(msvc6::MsvcString *)0x007B7778) /* "User" */
#define g_msTitleW       (::game::states::addons::CStateMDRandomMapParameters::GameName()) /* the wide game name: the format with the player's name */
#define g_msFrameInit    GAME_VAR(uint8_t, 0x007B872E)  /* bit 0: the last render time is set (RunFrame) */
#define g_msLastRender   GAME_VAR(DWORD, 0x007B8730)   /* the last render (timeGetTime) */

namespace game::states::lobby {

/* a narrow buffer is released as the original's inline code does it: the reference byte before the buffer is 0 or
 * 0xFF (the block is freed from ptr - 1), otherwise the byte is decremented (the same code as CStateLobbyConnect) */
static void ReleaseNarrow(char *ptr)
{
    if (ptr == nullptr)
        return;
    unsigned char *rc = (unsigned char *)ptr - 1;
    if (*rc == 0 || *rc == 0xFF)
        util::Free(ptr - 1);
    else
        *rc = (unsigned char)(*rc - 1);
}

/* a string of the settings: a temporary string with the flag as its allocator byte gets the text, and the global is
 * assigned from it (the original's three copies: "Singleplayer", "Multiplayer", "User") */
static void AssignNamedText(msvc6::MsvcString &dst, const char *text, uint8_t flag)
{
    msvc6::MsvcString tmp;
    tmp.InitEmpty();
    tmp.allocator = (char)flag;
    tmp.Assign(text);
    dst.Assign(tmp);
    tmp.Free();
}

/* 0x4D18F0: the factory (the state is 0x14 bytes; the flag is passed on) */
CGameState *CC_CDECL CStateLobbyMapSettings::Create(int flag)
{
    void *mem = util::Alloc<CStateLobbyMapSettings>();
    if (mem == nullptr)
        return nullptr;
    return new (mem) CStateLobbyMapSettings(flag);
}

/* 0x4D1950: the vtable, the flag and the state's fields are set; the network object of an earlier screen is dropped;
 * the game settings are replaced by new ones; the list is zeroed; the three texts are set ("Singleplayer",
 * "Multiplayer", "User"); the dialog is opened; the wide game name is made from the text 0x315 (a format with the
 * player's name); the map scanner fills the list. */
CStateLobbyMapSettings::CStateLobbyMapSettings(int flagArg)
{
    *(void **)this = (void *)MS_VTABLE;
    g_msNetError = 0;
    flag = (uint8_t)flagArg;
    word08 = 0;
    byte0C = 1;
    g_msArg = flag;

    if (::game::net::CNetGame::Current() != nullptr) {
        void **vt = *(void ***)::game::net::CNetGame::Current();
        ((void (CC_THISCALL *)(void *, int))vt[0])(::game::net::CNetGame::Current(), 1);
        ::game::net::CNetGame::Current() = nullptr;
    }

    game::CGameSettings *old = ::game::CGameSettings::Current();
    if (old != nullptr) {
        old->~CGameSettings();
        util::Free(old);
        ::game::CGameSettings::Current() = nullptr;
    }
    void *settingsMem = game_new(MS_SETTINGS_SIZE);
    ::game::CGameSettings::Current() = (settingsMem != nullptr) ? new (settingsMem) game::CGameSettings() : nullptr;

    for (int i = 0; i < MS_LIST_SLOTS; i++)
        g_msEntries[i] = nullptr;

    AssignNamedText(g_msSingleText, "Singleplayer", flag);
    AssignNamedText(g_msMultiText, "Multiplayer", flag);
    AssignNamedText(g_msUserText, "User", flag);

    g_msSub = 0;
    g_msIsMulti = (flag != 0) ? 1 : 0;
    Open();
    g_msCursor = g_msEntries;

    /* the wide name: the text 0x315 is converted; "dummy" is replaced by the format "%s's Game"; the format is
     * filled with the player's name and the result is the wide name */
    wchar_t text[0x200];
    MS_MBSTOWCS(text, resources::CTextManager::Current()->GetText(MS_TEXT_ID), 0x200);
    if (MS_WCSCMP(text, MS_TEXT_DUMMY) == 0)
        MS_WCSCPY(text, MS_TEXT_FORMAT);

    msvc6::MsvcWString player; /* a copy of the player's name (the original does not free this copy) */
    ::config::CConfigManager::CopyPlayerName(&player);
    wchar_t out[0x200];
    MS_SWPRINTF(out, text, player.CStr());
    g_msTitleW.Assign(out, (unsigned)MS_WCSLEN(out));

    MS_SCAN_MAPS(this);
}

/* 0x4D1D90: the vtable is set, the dialog is closed, the list is freed, the base vtable is set */
CStateLobbyMapSettings::~CStateLobbyMapSettings()
{
    *(void **)this = (void *)MS_VTABLE;
    engine::IGuiEngine::Current()->CloseDialog(dialogId);
    ClearEntries();
    *(void **)this = (void *)MS_VTABLE_BASE;
}

/* 0x4D2580: the entry's strings are released in the order C (+0x48), B (+0x10), A (+0x00); each pointer and its len
 * and res are zeroed. The entry itself is freed by ClearEntries. */
void CStateLobbyMapSettings::FreeEntry(CMapEntry *e)
{
    ReleaseNarrow(e->strC.ptr);
    e->strC.ptr = nullptr;
    e->strC.len = 0;
    e->strC.res = 0;
    ReleaseNarrow(e->strB.ptr);
    e->strB.ptr = nullptr;
    e->strB.len = 0;
    e->strB.res = 0;
    ReleaseNarrow(e->strA.ptr);
    e->strA.ptr = nullptr;
    e->strA.len = 0;
    e->strA.res = 0;
}

/* 0x4D2530: every entry of the list is freed (its strings, then the entry itself) and its slot zeroed; then the cursor
 * and the count are zeroed */
void CStateLobbyMapSettings::ClearEntries()
{
    for (int i = 0; i < MS_LIST_SLOTS; i++) {
        CMapEntry *e = g_msEntries[i];
        if (e != nullptr) {
            FreeEntry(e);
            util::Free(e);
            g_msEntries[i] = nullptr;
        }
    }
    g_msCursor = nullptr;
    g_msCount = 0;
}

/* 0x4D3190: the dialog id is 3 when the flag is set, 0x12 otherwise (kept in the object and in g_currentDialog); the
 * dialog is opened with the original's procedure */
void CStateLobbyMapSettings::Open()
{
    dialogId = (flag != 0) ? MS_DIALOG_MULTI : MS_DIALOG_SINGLE;
    g_currentDialog = dialogId;
    engine::IGuiEngine::Current()->OpenDialog(dialogId, MS_PROC);
}

/* 0x4D2620: a frame at most every 30 ms (the shared lobby frame) */
bool CStateLobbyMapSettings::Run()
{
    return RunFrame(g_msFrameInit, g_msLastRender);
}

/* 0x4D3720 (thiscall; ret 0): a bubble sort of the map list. g_msCount - 1 passes; in each pass every neighbour pair
 * (i, i+1) is compared by 0x4D3780 (this, i, i+1) and swapped when the int result is below 0. eax is not a result
 * (its value at the ret is left over from the loops), so the port is void. */
void CStateLobbyMapSettings::SortEntries()
{
    for (int pass = 0; pass < g_msCount - 1; ++pass)
    {
        for (int i = 0; i < g_msCount - 1; ++i)
        {
            int r = ((int (CC_THISCALL *)(void *, int, int))0x004D3780)(this, i, i + 1);
            if (r < 0)
            {
                CMapEntry *tmp = g_msEntries[i];
                g_msEntries[i] = g_msEntries[i + 1];
                g_msEntries[i + 1] = tmp;
            }
        }
    }
}

}

/* hook entry points: the thiscall ones take the state in ECX, see CStateLobbyConnect.cpp for the pattern */
::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_ctor(::game::states::lobby::CStateLobbyMapSettings *self, int flag)
{
    return new (self) ::game::states::lobby::CStateLobbyMapSettings(flag);
}

::game::states::lobby::CStateLobbyMapSettings *CC_THISCALL S4R_CStateLobbyMapSettings_DeletingDtor(::game::states::lobby::CStateLobbyMapSettings *self, int flags)
{
    self->CStateLobbyMapSettings::~CStateLobbyMapSettings();
    if (flags & 1)
        util::Free(self);
    return self;
}

void CC_THISCALL S4R_CStateLobbyMapSettings_dtor(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::~CStateLobbyMapSettings();
}

bool CC_THISCALL S4R_CStateLobbyMapSettings_Run(::game::states::lobby::CStateLobbyMapSettings *self)
{
    return self->CStateLobbyMapSettings::Run();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_Open(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::Open();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_SortEntries(::game::states::lobby::CStateLobbyMapSettings *self)
{
    self->CStateLobbyMapSettings::SortEntries();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_ClearEntries(::game::states::lobby::CStateLobbyMapSettings *self)
{
    (void)self;
    CStateLobbyMapSettings::ClearEntries();
}

void CC_THISCALL S4R_CStateLobbyMapSettings_FreeEntry(::game::states::lobby::CMapEntry *e)
{
    ::game::states::lobby::CStateLobbyMapSettings::FreeEntry(e);
}
