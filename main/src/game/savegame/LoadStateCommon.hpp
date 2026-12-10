/* game/savegame/LoadStateCommon.hpp - what the "Load Game" states, the save list and the loader share (private to those files) */
#ifndef S4R_LOADSTATECOMMON_HPP
#define S4R_LOADSTATECOMMON_HPP

#include "s4.h"

#include "game/CGameSettings.hpp"

#include "engine/IGfxEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

#define DLG_LOAD_TYPE 5
#define DLG_LOAD_GAME 6

/* commands (CEvn_Event::type) */
#define EV_KEY_B          0x0B /* keyboard events: wParam = virtual key */
#define EV_KEY_D          0x0D
#define VK_ESC            0x1B
#define CMD_LT_KIND0      0x59 /* CStateLoadGame(0): kind 3; no control of dialog 5 sends it */
#define CMD_LT_SINGLE     0x5A /* CStateLoadGame(1): kind 3, single player (control 0x95F) */
#define CMD_LT_KIND1      0x5B /* CStateLoadGame(2): kind 1 (control 0x956) */
#define CMD_LT_KIND2      0x5C /* CStateLoadGame(3): kind 2 (control 0x957) */
#define CMD_LT_BACK       0x5D
#define CMD_LG_BACK       0x5E
#define CMD_LG_OK         0x5F /* wParam = selected entry (not used: the name is in g_saveName) */
#define TEXT_LOAD_ERROR   0x960 /* message box when loading fails */
#define TEXT_LOAD_TITLE   0x4D0

#define g_loadTypeRenderInit GAME_VAR(uint8_t, 0x007B75C8) /* function statics of the Run members */
#define g_loadTypeLastRender GAME_VAR(DWORD, 0x007B75C4)
#define g_loadGameRenderInit GAME_VAR(uint8_t, 0x007B75B8)
#define g_loadGameLastRender GAME_VAR(DWORD, 0x007B6610)

#define g_loadSelected  GAME_VAR(int, 0x00A15864)        /* index of the chosen save */
#define g_loadScroll    GAME_VAR(int, 0x00A1586C)        /* index of the first row */
#define g_loadRows      ((const int (*)[2])0x005FE01C)   /* [18]: name and text control of each row */
#define LOAD_ROWS       18

#define game_operator_plus_sc     ((msvc6::MsvcString * (CC_CDECL *)(msvc6::MsvcString *, const msvc6::MsvcString *, const char *))0x005B0118) /* string + "text" */
#define g_briefingSubtitle        (*(msvc6::MsvcString *)0x007B43FC) /* control 0x815 of the briefing, CStateLocalType.cpp */

/* MSVCRT, through the game's IAT */
namespace msvc6 {
struct MsvcFindData { unsigned attrib; int32_t timeCreate, timeAccess, timeWrite; uint32_t size; char name[260]; };
}
#define crt_findfirst   ((intptr_t (CC_CDECL *)(const char *, msvc6::MsvcFindData *))IAT_PTR(0x005C1724))
#define crt_findnext    ((int (CC_CDECL *)(intptr_t, msvc6::MsvcFindData *))IAT_PTR(0x005C171C))
#define crt_mbsstr      ((unsigned char *(CC_CDECL *)(const unsigned char *, const unsigned char *))IAT_PTR(0x005C1734))
#define MSVCP60_AppendN ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const char *, unsigned))IAT_PTR(0x005C13BC))

static inline void Append(msvc6::MsvcString &s, const char *text) { MSVCP60_AppendN(&s, text, (unsigned)strlen(text)); }

/* delete g_gameSettings (inlined: ~game::CGameSettings + operator delete) */
static inline void DeleteGameSettings()
{
    char *gs = g_gameSettings;
    if (gs) {
        ((game::CGameSettings *)gs)->game::CGameSettings::~CGameSettings();
        game_delete(gs);
        g_gameSettings = NULL;
    }
}

static inline void SetGuiModeIfNeeded()
{
    if (!engine::IGfxEngine::Current() || !engine::IGfxEngine::Current()->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
}

/* Run of the menu states: render the GUI at most every 30 ms (function-static timer) */
static inline void RenderMenu(uint8_t &init, DWORD &last)
{
    if (!(init & 1)) {
        init |= 1;
        last = timeGetTime();
    }
    if (last + 30 < timeGetTime()) {
        last = timeGetTime();
        engine::IGuiEngine::Current()->RenderGui();
        engine::IGfxEngine::Current()->RenderFrame(false, false);
        engine::IGfxEngine::Current()->ShowFrame();
    }
}

static inline void SetTooltip(int param) { engine::IGuiEngine::Current()->SetTooltip(param == -1 ? g_emptyText : resources::CTextManager::Current()->GetText(param)); }
static inline void SetTooltipExt(int param) { engine::IGuiEngine::Current()->SetTooltipExt(param == -1 ? g_emptyText : resources::CTextManager::Current()->GetText(param)); }


/* the header of a map or save game (chunk 0x82), read by S4R_MapAddOnsAvailable; 0x858 bytes */
namespace game::savegame {
struct SaveHeader {
    const void *vtable;   /* 0x5D91B0: vfunc 0 reads it from the archive */
    uint32_t    flags;    /* +4: version and the add-ons needed (CExtraCD.cpp) */
    int         campaign; /* +8: 0 = no campaign; 5..10 need the Mission CD */
    int         unk0C;
    int         kind;     /* +0x10: the game kind (game::CGameSettings +0x290) */
    uint8_t     unk14[0x164 - 0x14];
    char        text[0x42C - 0x164]; /* +0x164: the text shown in the list */
    char        subtitle[0x858 - 0x42C]; /* +0x42C: the text the loader keeps for the screen */
};
}
#define VTBL_SaveHeader ((const void *)0x005D91B0)
#define VTBL_CUserLogoChunk ((const void *)0x005D9914)

#endif
