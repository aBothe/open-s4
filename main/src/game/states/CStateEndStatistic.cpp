/**
 * @file CStateEndStatistic.cpp
 * @brief CStateEndStatistic
 * @details
 *   CStateEndStatistic, the statistics after a game (dialog 0xD, details dialog 0x15)
 */

/*
 * CStateEndStatistic.cpp - CStateEndStatistic, the statistics after a game (dialog 0xD, details dialog 0x15)
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "io/CFileSystem.hpp"
#include "game/CGameStateHandler.hpp"

using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::states::menus::CStateEndStatistic;
using msvc6::MsvcString;

CGameState *CC_CDECL CStateEndStatistic::Create(int param) { return new CStateEndStatistic(param); }

CStateEndStatistic::CStateEndStatistic(int)
{
    /* the game's vtable 0x005D8EC8 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8EC8;
    SetGuiModeIfNeeded();
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, 0);
    S4R_Log("end statistic state created");
    MsvcString music;
    music.InitEmpty();
    if (::io::CFileSystem::Current()->FindFile(&music, "Snd\\Romans*.mp3", 0x20001))
        resources::CSoundManager::Current()->PlayMusic(5, 4, music.CStr());
    else
        resources::CSoundManager::Current()->StopMusic();
    music.Free();
}

CStateEndStatistic::~CStateEndStatistic() { engine::IGuiEngine::Current()->CloseDialog(DLG_END_STATISTIC); }

void CStateEndStatistic::Open() { S4R_OpenStartScreensWith(DLG_END_STATISTIC, S4R_EndStatisticDialogProc); }

/* 0x4C4680, a copy of 0x4D6050 for dialog 0xD */
bool CStateEndStatistic::CreateGui(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, DLG_END_STATISTIC, S4R_EndStatisticDialogProc);
}

bool CStateEndStatistic::Run()
{
    RenderMenu(CStateEndStatistic::RenderInit(), CStateEndStatistic::LastRender());
    return true;
}

bool CStateEndStatistic::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        /* bug of the original kept: this state does not handle 0x5D, so Esc does nothing here */
        S4R_SendCommand(CMD_STAT_ESC);
        return true;
    case EV_KEY_D:
        if (ev->wParam == VK_ESC)
            S4R_SendCommand(CStateEndStatistic::DetailsOpen() == 1 ? CMD_STAT_DETAILS_CLOSE : CMD_STAT_CLOSE);
        return true;
    case CMD_STAT_DETAILS:
        engine::IGuiEngine::Current()->CloseDialog(DLG_END_STATISTIC);
        engine::IGuiEngine::Current()->OpenDialog(DLG_STAT_DETAILS, CStateEndStatistic::DetailsDialogProc);
        CStateEndStatistic::InitDetails(ev->wParam);
        CStateEndStatistic::DetailsOpen() = 1;
        return true;
    case CMD_STAT_CLOSE: /* on to the next state in the list */
        S4R_Log("end statistic closed");
        ::game::CGameStateHandler::StateListChanged() = 1;
        return true;
    case CMD_STAT_DETAILS_CLOSE:
        engine::IGuiEngine::Current()->CloseDialog(DLG_STAT_DETAILS);
        engine::IGuiEngine::Current()->OpenDialog(DLG_END_STATISTIC, S4R_EndStatisticDialogProc);
        CStateEndStatistic::DetailsOpen() = 0;
        return true;
    default:
        return false;
    }
}

bool CC_CDECL S4R_EndStatisticDialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        CStateEndStatistic::StrengthPage() = 1;
        CStateEndStatistic::InitStatistic();
        engine::IGuiEngine::Current()->SelectControl(DLG_END_STATISTIC, 0xA19, true);
        break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK: {
        int id = ctrl & 0xFFFF;
        if (id == 0xA07) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_STAT_CLOSE);
        } else if (id >= 0xA08 && id <= 0xA0F) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_STAT_DETAILS, id - 0xA07);
        } else if (id == 0xA18 || id == 0xA19) {
            CStateEndStatistic::StrengthPage() = id == 0xA19;
            CStateEndStatistic::UpdateStatistic();
        } else if (id == 0xA71) {
            S4R_GuiSound(2);
            const char *text = engine::IGuiEngine::Current()->GetText(DLG_END_STATISTIC, 0xA65);
            MsvcString  s;
            s.InitEmpty();
            ((void (CC_THISCALL *)(void *, const char *, MsvcString *))VFUNC(::game::states::menus::CStateEndStatistic::Obj65D6D0(), 9))(::game::states::menus::CStateEndStatistic::Obj65D6D0(), text, &s);
            ((void (CC_THISCALL *)(void *, MsvcString *))VFUNC(CStateEndStatistic::Obj653FA8(), 0))(CStateEndStatistic::Obj653FA8(), &s);
            s.Free();
        }
        break;
    }
    }
    return true;
}

S4R_STATE_THUNKS(CStateEndStatistic)
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(CStateEndStatistic *self, void *guiSet) { return self->CreateGui(guiSet); }
