/**
 * @file CStateLoadGame.cpp
 * @brief CGameStateHandler, CStateLoadGame: "Load Game" and the save list
 * @details
 *   "Load Game" from the main menu, and the settings a save header gives to the new game (`S4R_ReadSaveSettings`,
 *   0x4E69F0: the players, teams, map name and the race table from the save's data chunk).
 *   CStateLoadType, the kind of save (dialog 5, 0x4CB930). CStateLoadGame, the list of saves (dialog 6, 0x4CAB50):
 *   OK hands the name to the loader (0x4D5C50), which reads the chosen save's header with its
 *   `catch (CBBFileException&)` / `catch (CS4InvalidMapException&)`, creates new game settings and the network object,
 *   and pushes CStateGame or the network lobby. Their dialog procedures and list rows (0x53C680, 0x53C070, 0x53BD70).
 *   The save list is also used by the in-game save dialog: the row chosen there (`S4R_SelectSaveRow`, 0x55E480) with
 *   the same name field and OK button; its scroll global at 0xA18258 is set to 0 by the dialog's refresh (0x55E6A0) and
 *   moved by one row at 0x55EB3C, the wheel handlers. The list is `Save\*.exe` whose header (read by 0x4CB600 in an
 *   emulated `catch (...)`) has the kind asked for (0x4CB080, 0x4CB520, 0x4CB560).
 *   Checked with `tools/test/loadtest.ps1`: same screens as the original, identical seed traces of the loaded game with
 *   and without these hooks, and the same error screen for a save that disappeared (`-DeleteBeforeOk`).
 */

/*
 * CStateLoadGame.cpp - CStateLoadGame, the list of saves (dialog 6); OK loads the chosen one (SaveLoader.cpp)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/states/StateFactories.hpp"
#include "game/savegame/LoadStateCommon.hpp"

using game::savegame::LoadMenuGlobals;

#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameStateHandler.hpp"

#include "engine/IGfxEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "game/savegame/SaveEntry.hpp"

using engine::CEvn_Event;
using engine::IGuiEngine;
using ::game::CGameStateHandler;
using ::game::states::menus::CStateLoadGame;
using ::game::states::menus::SaveEntry;
using ::game::states::CGameState;
using msvc6::MsvcString;

CGameState *CC_CDECL CStateLoadGame::Create(int param) { return new CStateLoadGame(param); }

CStateLoadGame::CStateLoadGame(int param)
{
    /* the game's vtable 0x005D91A0 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D91A0);
    SetGuiModeIfNeeded();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
    /* bug of the original kept: the table is cleared before S4R_BuildSaveList frees it, so the
       entries of the previous list are never freed */
    memset(::game::states::menus::CStateLoadGame::SaveTable(), 0, 1000 * sizeof(SaveEntry *));
    switch ((uint8_t)param) {
    case 0: saveType = 3; subType = 4; break;
    case 1: saveType = 3; subType = 1; break;
    case 2: saveType = 1; subType = 0; break;
    case 3: saveType = 2; subType = 0; break;
    /* other values leave both fields as new returned them, as in the original */
    }
    S4R_BuildSaveList(saveType, subType, 0);
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
    S4R_Log("load game state created, kind %d, %d saves", saveType, ::game::states::menus::SaveListGlobals::Instance().count);
}

CStateLoadGame::~CStateLoadGame() { engine::IGuiEngine::Current()->CloseDialog(DLG_LOAD_GAME); }

void CStateLoadGame::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_LOAD_GAME, S4R_LoadGameDialogProc); }

bool CStateLoadGame::Run()
{
    RenderMenu(LoadMenuGlobals::GameRenderInit(), LoadMenuGlobals::GameLastRender());
    return true;
}

bool CStateLoadGame::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_D:
        if (ev->wParam == VK_ESC)
            S4R_SendCommand(CMD_LG_BACK);
        return true;
    case CMD_LG_BACK:
        CGameStateHandler::PushStateInlined(STATE_LOAD_TYPE, 0);
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case CMD_LG_OK: {
        engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Hourglass);
        S4R_Log("loading save '%s'", ::game::states::menus::SaveListGlobals::Instance().saveName.CStr());
        MsvcString name;
        name.InitEmpty();
        name.Assign(::game::states::menus::SaveListGlobals::Instance().saveName);
        if (!S4R_LoadSave(name)) { /* destroys `name` */
            CGameStateHandler::PushStateInlined(STATE_MESSAGE, TEXT_LOAD_ERROR);
            CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0);
            ::game::CGameStateHandler::StateListChanged() = 1;
        }
        return true;
    }
    default:
        return false;
    }
}

/* 0x53c040 */
void CC_CDECL S4R_InitLoadGameDialog()
{
    if (resources::CTextManager::Current())
        engine::IGuiEngine::Current()->SetText(DLG_LOAD_GAME, 0x922, resources::CTextManager::Current()->GetText(TEXT_LOAD_TITLE));
}

/* 0x53bd70 - fill the 18 rows from the first shown entry; the chosen one is drawn with font 2 and
   its name becomes g_saveName */
void CC_CDECL S4R_UpdateSaveListRows()
{
    IGuiEngine *gui = engine::IGuiEngine::Current();
    for (int i = 0; i < LOAD_ROWS; i++) {
        const int *row = LoadMenuGlobals::Rows()[i];
        int        idx = LoadMenuGlobals::Scroll() + i;
        /* bug of the original kept: the row number is tested against the count, not the entry index;
           with a scroll position left from a longer list, rows past the end read empty table slots */
        if (i < game::states::menus::SaveListGlobals::Instance().count && game::states::menus::SaveListGlobals::Instance().list) {
            int font;
            if (idx == LoadMenuGlobals::Selected()) {
                game::states::menus::SaveListGlobals::Instance().saveName.Assign(game::states::menus::SaveListGlobals::Instance().list[idx]->name);
                font = 2;
            } else {
                font = 1;
            }
            gui->SetText(DLG_LOAD_GAME, row[0], game::states::menus::SaveListGlobals::Instance().list[idx]->name.CStr());
            gui->SetText(DLG_LOAD_GAME, row[1], game::states::menus::SaveListGlobals::Instance().list[idx]->text.CStr());
            gui->SetControlVisibility(DLG_LOAD_GAME, row[0], true);
            gui->SetControlVisibility(DLG_LOAD_GAME, row[1], true);
            gui->SetFontTemplate(DLG_LOAD_GAME, row[0], font);
            gui->SetFontTemplate(DLG_LOAD_GAME, row[1], 0xC);
        } else {
            gui->SetControlVisibility(DLG_LOAD_GAME, row[0], false);
            gui->SetControlVisibility(DLG_LOAD_GAME, row[1], false);
        }
    }
}

static void RefreshRows()
{
    S4R_GuiSound(2);
    S4R_UpdateSaveListRows();
}

/* 0x53c070 */
bool CC_CDECL S4R_LoadGameDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN: {
        bool more = false;
        S4R_InitLoadGameDialog();
        /* bug of the original kept: the scroll position is never reset */
        LoadMenuGlobals::Selected() = 0;
        if (game::states::menus::SaveListGlobals::Instance().count <= 0) {
            engine::IGuiEngine::Current()->EnableControl(DLG_LOAD_GAME, 0x926, false);
        } else {
            engine::IGuiEngine::Current()->EnableControl(DLG_LOAD_GAME, 0x926, true);
            if (game::states::menus::SaveListGlobals::Instance().count > LOAD_ROWS)
                more = true;
            S4R_UpdateSaveListRows();
        }
        engine::IGuiEngine::Current()->EnableControl(DLG_LOAD_GAME, 0x924, more);
        engine::IGuiEngine::Current()->EnableControl(DLG_LOAD_GAME, 0x925, more);
        break;
    }
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0) {
            if (LoadMenuGlobals::Scroll() > 0) {
                LoadMenuGlobals::Scroll()--;
                RefreshRows();
            }
        } else if (delta < 0) {
            if (LoadMenuGlobals::Scroll() + LOAD_ROWS < game::states::menus::SaveListGlobals::Instance().count) {
                LoadMenuGlobals::Scroll()++;
                RefreshRows();
            }
        }
        break;
    }
    case GUI_EVENT_CLICK: {
        int id = ctrl & 0xFFFF;
        switch (id) {
        case 0x923: /* back */
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_LG_BACK);
            break;
        case 0x924: /* up */
            if (LoadMenuGlobals::Scroll() > 0) {
                LoadMenuGlobals::Scroll()--;
                RefreshRows();
            }
            break;
        case 0x925: /* down */
            if (LoadMenuGlobals::Scroll() + LOAD_ROWS < game::states::menus::SaveListGlobals::Instance().count) {
                LoadMenuGlobals::Scroll()++;
                RefreshRows();
            }
            break;
        case 0x926: /* OK */
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_LG_OK, (unsigned)LoadMenuGlobals::Selected());
            break;
        default:
            /* a row: name controls 0x927 (row 0), 0x929..0x939 (rows 1..17), text controls 0x928, 0x93A..0x94A */
            if (id >= 0x927 && id <= 0x94A) {
                int row = id <= 0x928 ? 0 : id <= 0x939 ? id - 0x928 : id - 0x939;
                LoadMenuGlobals::Selected() = LoadMenuGlobals::Scroll() + row;
                RefreshRows();
            }
            break;
        }
        break;
    }
    }
    return true;
}

/* 0x4cac10 (thiscall, no argument; ret 0): the destructor of the save list's globals object at 0x7B65F0 (the int at +0, the
 * save list pointer at +4, the count at +8, SaveName at +0xC, the net-game byte at +0x1C). Reached through the atexit thunk
 * 0x4cac00, which passes 0x7B65F0 as this. It releases the string at +0xC: the library's release (the count byte before the
 * buffer; a count of 0 or 0xFF frees it, else it is decremented), then ptr, len and res are cleared. The rebuild runs the same
 * release on that string. */
void CC_THISCALL S4R_SaveListGlobals_dtor(game::states::menus::SaveListGlobals *self)
{
    self->Destroy();
}

S4R_STATE_THUNKS(CStateLoadGame)
