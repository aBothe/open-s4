/*
 * CStateMDRandomMapParameters.cpp - CStateMDRandomMapParameters, the random map parameters screen (opened from the
 * Single Player map settings). Step 2 of the rebuild: the constructor 0x4DAB80 with the state block (0x7B8860), the
 * game name string (0x7B772C) and the settings object. Step 1: the factory 0x4DAB20, the deleting dtor 0x4DAEF0 and its
 * body 0x4DAF10, Run 0x4DBC00 and the dialog open helper 0x4DBC70. Still original: HandleEvent 0x4DAF60 (step 3, called
 * through its address), the helpers 0x4DBC90 and 0x4DBD20 (step 3), the dialog procedure 0x548070 and the helpers it
 * calls (0x5472F0 and its neighbours), which read the state block.
 */
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"
#include "addons/CMissionCD.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6.h"

using ::game::states::CGameState;
using ::game::states::addons::CStateMDRandomMapParameters;
using msvc6::MsvcWString;

#define RANDOM_MAP_OBJECT_SIZE   0x0C       /* 0x4DAB20: the factory allocates 12 bytes (the object is larger than its vptr) */
#define RANDOM_MAP_CLOSE_DLG     9          /* 0x4DAF10: the dtor body closes dialog 9 */
#define RANDOM_MAP_START_DLG     6          /* 0x4DAB80: the Mission CD start screen 6 (ShowStartScreen) for the constructor */
#define RANDOM_MAP_DIALOG_PROC   0x00548070 /* 0x4DBC70 / 0x4DAB80: the dialog procedure of the screen (original, not rebuilt yet) */
#define RANDOM_MAP_FRAME_MS      30         /* 0x4DBC00: the frame period of Run */
#define RANDOM_MAP_GAME_SETTINGS 0x4C4      /* 0x4DAB80: the size of the settings object (CGameSettings) */
#define RANDOM_MAP_SEED_RANGE    1000000    /* 0x4DAB80: the seed is a remainder of the two rand() values */
#define RANDOM_MAP_TEXT_GAME     0x315      /* 0x4DAB80: the text of the game name ("%s's game"), a format with the player's name */
#define RANDOM_MAP_TEXT_BUFFER   0x200      /* 0x4DAB80: the count of mbstowcs (the buffer of the original has 256 wide characters) */
#define RANDOM_MAP_NAME_CHARS    0x100      /* 0x4DAB80: the output buffer of the game name (the original's is larger, see BUGS.md) */

/* the game's CRT imports used by the constructor (cdecl; swprintf is variadic) */
#define crt_wcscmp  ((int (CC_CDECL *)(const wchar_t *, const wchar_t *))IAT_PTR(0x005C1778))
#define crt_swprintf ((int (CC_CDECL *)(wchar_t *, const wchar_t *, ...))IAT_PTR(0x005C177C))

/* the settings of the map screen that the constructor writes (the globals have no owner class yet: the Map Settings screen
   reads them; their names come from their addresses) */
#define g_mapSetup_7710    GAME_VAR(int, 0x007B7710)   /* 0 */
#define g_mapSetup_770C    GAME_VAR(int, 0x007B770C)   /* 1 */
#define g_mapSetup_7700    GAME_VAR(int, 0x007B7700)   /* 2 */
#define g_mapSetup_76FC    GAME_VAR(int, 0x007B76FC)   /* 2 (the "Players" of the Map Settings are 2 by default) */
#define g_mapSetup_7708    GAME_VAR(int, 0x007B7708)   /* 2 */
#define g_mapSetup_7726    GAME_VAR(uint8_t, 0x007B7726) /* 1 */
#define g_mapSetup_7727    GAME_VAR(uint8_t, 0x007B7727) /* 1 */

/* 0x4DAB20: the factory (cdecl). The object is allocated with the game's operator new (0 when that fails), constructed
 * and returned. The SEH frame of the original (a failed constructor deletes the object) is not reproduced, see SKILL.md. */
CGameState *CC_CDECL CStateMDRandomMapParameters::Create(int param)
{
    void *mem = game_new(RANDOM_MAP_OBJECT_SIZE);
    if (mem == nullptr)
        return nullptr;
    new (mem) CStateMDRandomMapParameters(param);
    return (CGameState *)mem;
}

/* 0x4DAB80: the constructor. The flag selects the dialog (7 for 0, 6 otherwise); the GUI mode is set; a network game of an
 * earlier screen and the settings object are deleted; the Mission CD's start screen 6 is shown with the procedure. When
 * the settings exist after that (ShowStartScreen could create them), only the dialog is opened. Otherwise a new settings
 * object is made, the state block is set (the seed is a random number), the dialog opens and the game name is written. */
CStateMDRandomMapParameters::CStateMDRandomMapParameters(int flag)
{
    /* the game's vtable 0x5DA114 replaces the compiled one: the game's dynamic_cast (__RTDynamicCast) reads the MSVC RTTI
       locator at vptr[-1], which the compiled vtable (-fno-rtti) does not have. The three slots of 0x5DA114 are the hooks
       of this class (dtor 0x4DAEF0, Run 0x4DBC00) and HandleEvent 0x4DAF60 (original, called by its address). */
    *(void **)this = (void *)0x005DA114;
    m_flag = (uint8_t)flag;
    g_currentDialog = (m_flag != 0) ? 6 : 7;
    SetGuiModeIfNeeded();
    if (::game::net::CNetGame::Current() != nullptr) {
        CppDeleteObject(::game::net::CNetGame::Current(), 0);
        ::game::net::CNetGame::Current() = nullptr;
    }
    DeleteGameSettings();
    ::addons::CMissionCD::Current()->ShowStartScreen(RANDOM_MAP_START_DLG, (int)(uintptr_t)RANDOM_MAP_DIALOG_PROC);
    if (::game::CGameSettings::Current() != nullptr) {
        Open();
        return;
    }
    void *mem = game_new(RANDOM_MAP_GAME_SETTINGS);
    ::game::CGameSettings::Current() = mem ? new (mem) ::game::CGameSettings : nullptr;

    /* the state block: all 0xB8 bytes are zero, then the values of the screen */
    State &block = Block();
    uint32_t *words = (uint32_t *)&block;
    for (int i = 0; i < (int)(sizeof(State) / sizeof(uint32_t)); i++)
        words[i] = 0;
    g_mapSetup_7710 = 0;
    g_mapSetup_770C = 1;
    g_mapSetup_7700 = 2;
    g_mapSetup_76FC = 2;
    g_mapSetup_7726 = 1;
    g_mapSetup_7727 = 1;
    g_mapSetup_7708 = 2;
    block.size     = sizeof(State);
    block.landMass = 70;
    block.unk20    = 2;
    /* the seed: two rand() calls, in this order (the first one is multiplied by 32767); the sum is below 2^31 */
    int r1 = crt_rand();
    uint32_t part = (uint32_t)r1 * 32767u;
    int r2 = crt_rand();
    block.seed = (uint32_t)(part + (uint32_t)r2) % RANDOM_MAP_SEED_RANGE;
    block.unk10 = 10;
    block.mapSize = 0x200;
    for (int i = 0; i < 9; i++) {
        block.entries[i].size  = 0x10;
        block.entries[i].value = -1;
        block.entries[i].unk8  = 0;
        block.entries[i].unkC  = 0;
    }
    Open();

    /* the game name: the text of the game name is converted, the default format is used when the text is missing (the
       text "dummy"), the player's name is inserted and the result is the game name */
    wchar_t text[RANDOM_MAP_TEXT_BUFFER];
    crt_mbstowcs(text, ::resources::CTextManager::Current()->GetText(RANDOM_MAP_TEXT_GAME), RANDOM_MAP_TEXT_BUFFER);
    if (crt_wcscmp(text, L"dummy") == 0)
        crt_wcscpy(text, L"%s's Game");
    MsvcWString playerName;
    playerName.InitEmpty();
    MsvcWString *player = FUN_004bdae0_GetPlayerName(&playerName);
    wchar_t name[RANDOM_MAP_NAME_CHARS];
    crt_swprintf(name, text, player->CStr());
    playerName.Free();
    size_t len = crt_wcslen(name);
    GameName().Assign(name, (unsigned)len);

    S4R_Log("random map parameters state created, flag %d, seed %u", m_flag, block.seed);
}

/* 0x4DAF10: the dtor body. The dialog 9 is closed; the vtable is set by the compiler as the original does. */
CStateMDRandomMapParameters::~CStateMDRandomMapParameters()
{
    engine::IGuiEngine::Current()->CloseDialog(RANDOM_MAP_CLOSE_DLG);
}

/* 0x4DBC00: a frame at most every 30 ms (the first call starts the clock). The GUI is drawn, the frame is rendered and
 * shown, then the clock is set to the time of the frame. */
bool CStateMDRandomMapParameters::Run()
{
    if (!(RenderFlags() & 1)) {
        RenderFlags() |= 1;
        LastRender() = timeGetTime();
    }
    DWORD now = timeGetTime();
    if (LastRender() + RANDOM_MAP_FRAME_MS < now) {
        LastRender() = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
    return true;
}

/* 0x4DBC70: the dialog is opened on g_currentDialog (the dialog id that the caller set) with the screen's procedure */
void CStateMDRandomMapParameters::Open()
{
    engine::IGuiEngine::Current()->OpenDialog(g_currentDialog, (GuiDialogProc)(uintptr_t)RANDOM_MAP_DIALOG_PROC);
}

/* 0x4DAF60: still original. Called through its address (the vtable of this class points here). */
bool CStateMDRandomMapParameters::HandleEvent(const engine::CEvn_Event *ev)
{
    return ((bool (CC_THISCALL *)(CStateMDRandomMapParameters *, const engine::CEvn_Event *))0x004DAF60)(this, ev);
}

/* hook entry points */
CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_ctor(CStateMDRandomMapParameters *self, int flag)
{
    return new (self) CStateMDRandomMapParameters(flag);
}
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(CStateMDRandomMapParameters *self) { return self->CStateMDRandomMapParameters::Run(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::Open(); }
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(CStateMDRandomMapParameters *self) { self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters(); }
CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(CStateMDRandomMapParameters *self, int flags)
{
    self->CStateMDRandomMapParameters::~CStateMDRandomMapParameters();
    if (flags & 1)
        operator delete(self);
    return self;
}
