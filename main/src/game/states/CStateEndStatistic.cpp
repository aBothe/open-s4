/**
 * @file CStateEndStatistic.cpp
 * @brief CStateEndStatistic
 * @details
 *   CStateEndStatistic, the statistics after a game (dialog 0xD, details dialog 0x15)
 */

/*
 * CStateEndStatistic.cpp - CStateEndStatistic, the statistics after a game (dialog 0xD, details dialog 0x15)
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/ForBuild.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "CClipboard.hpp"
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
    *(void **)this = (void *)EXE_ADDRESS(0x005D8EC8);
    SetGuiModeIfNeeded();
    Open();
    engine::IGfxEngine::Current()->SetCursorShape(true, engine::CursorShape::Arrow);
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
        engine::IGuiEngine::Current()->SelectControl(DLG_END_STATISTIC, engine::ForBuild<int32_t>(0xA19, 0xA18), true);
        break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK: {
        /* the control IDs of this dialog are one less in 2.50.1508 (the switch of the original starts at 0xA06 there) */
        int id = ctrl & 0xFFFF;
        const int32_t closeId = engine::ForBuild<int32_t>(0xA07, 0xA06);
        const int32_t strengthOffId = engine::ForBuild<int32_t>(0xA18, 0xA17);
        const int32_t strengthOnId = engine::ForBuild<int32_t>(0xA19, 0xA18);
        const int32_t textId = engine::ForBuild<int32_t>(0xA65, 0xA64);
        const int32_t clipboardId = engine::ForBuild<int32_t>(0xA71, 0xA70);
        if (id == closeId) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_STAT_CLOSE);
        } else if (id > closeId && id <= closeId + 8) {
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_STAT_DETAILS, id - closeId);
        } else if (id == strengthOffId || id == strengthOnId) {
            CStateEndStatistic::StrengthPage() = id == strengthOnId;
            CStateEndStatistic::UpdateStatistic();
        } else if (id == clipboardId) {
            S4R_GuiSound(2);
            const char *text = engine::IGuiEngine::Current()->GetText(DLG_END_STATISTIC, textId);
            MsvcString  s;
            s.InitEmpty();
            static_cast<CRandomMaps *>(CStateEndStatistic::Obj65D6D0())->CallParseMapName(text, &s);
            static_cast<CClipboard *>(CStateEndStatistic::Obj653FA8())->CallSetFromString(&s);
            s.Free();
        }
        break;
    }
    }
    return true;
}

S4R_STATE_THUNKS(CStateEndStatistic)
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(CStateEndStatistic *self, void *guiSet) { return self->CreateGui(guiSet); }
