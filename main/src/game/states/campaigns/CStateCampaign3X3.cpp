/**
 * @file CStateCampaign3X3.cpp
 * @brief CGameStateHandler, CStateCampaign3X3
 * @details
 *   CStateCampaign3X3, "The Three Races Campaign" (dialog 8), and the campaign progress stored in Config\MiscData2
 */

/*
 * CStateCampaign3X3.cpp - CStateCampaign3X3, "The Three Races Campaign" (dialog 8), and the campaign progress stored in Config\MiscData2.cfg (0x4E9470)
 */
#include "s4.h"
#include "util/Crc32.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/MenuStateCommon.hpp"
#include "config/CConfigManager.hpp"
#include "io/Cipher.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/campaigns/CStateCampaign3X3.hpp"

using config::CConfigManager;
using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateCampaign3X3;

/* ------------------------------------------------------------------------ */
/* 0x4E9470 - campaign progress                                              */
/* ------------------------------------------------------------------------ */

#define g_miscData05  GAME_VAR(int, 0x007B8CB8)
#define g_miscData06  GAME_VAR(int, 0x007B8CCC)
#define g_miscData07  GAME_VAR(int, 0x007B8CB4)
#define g_miscData01  ((uint8_t *)0x007B8D10) /* Data01..04: 16 encrypted bytes */
#define MISCDATA2     ((const char *)0x00655514) /* "MISCDATA2" */

/* Campaigns 1-4: a byte each in Data01..04 (encrypted, with a CRC), 5-9 / 11-16 / 17-20: 4 bits
   each in Data05 / Data06 / Data07, 10: bit 31 of Data05 (set when the campaigns 5-9 are won),
   21-24: always 15. */
int CC_CDECL S4R_GetCampaignProgress(int n)
{
    CConfigManager *cfg = config::CConfigManager::Current();
    if (n >= 5 && n < 11) {
        g_miscData05 = cfg->GetInt(MISCDATA2, (const char *)0x00655520, 0);
        if (n == 10)
            return (unsigned)g_miscData05 >> 31;
        return ((unsigned)g_miscData05 >> (4 * n - 20)) & 0xF;
    }
    if (n >= 11 && n < 17) {
        g_miscData06 = cfg->GetInt(MISCDATA2, (const char *)0x0065550C, 0);
        return ((unsigned)g_miscData06 >> (4 * n - 44)) & 0xF;
    }
    if (n >= 17 && n < 21) {
        g_miscData07 = cfg->GetInt(MISCDATA2, (const char *)0x00655504, 0);
        return ((unsigned)g_miscData07 >> (4 * n - 68)) & 0xF;
    }
    if (n >= 21 && n < 25)
        return 0xF;

    int *data = (int *)g_miscData01;
    data[0] = config::CConfigManager::Current()->GetInt(MISCDATA2, (const char *)0x006554FC, 0);
    data[1] = config::CConfigManager::Current()->GetInt(MISCDATA2, (const char *)0x006554F4, 0);
    data[2] = config::CConfigManager::Current()->GetInt(MISCDATA2, (const char *)0x006554EC, 0);
    data[3] = config::CConfigManager::Current()->GetInt(MISCDATA2, (const char *)0x006554E4, 0);
    uint8_t any = 0;
    for (unsigned i = 0; i < 16; i++)
        any |= g_miscData01[i];
    if (!any)
        return 0;

    /* decrypted in place; the CRC is kept in bytes 3, 6, 9 and 14 */
    S4R_MapDecrypt(g_miscData01, 16);
    unsigned stored = g_miscData01[3] | g_miscData01[6] << 8 | g_miscData01[9] << 16 | (unsigned)g_miscData01[14] << 24;
    g_miscData01[3] = g_miscData01[6] = g_miscData01[9] = g_miscData01[14] = 0;
    if (stored != util::Crc32::Checksum16(g_miscData01, 16)) {
        S4R_Trace("CGameSettings.cpp: CRC of campaign save invalid !!");
        return 0;
    }
    /* bug of the original kept: n = 0 reads before the data, n >= 25 after it */
    return g_miscData01[4 * (n - 1)];
}

CGameState *CC_CDECL CStateCampaign3X3::Create(int param) { return new CStateCampaign3X3(param); }

CStateCampaign3X3::CStateCampaign3X3(int)
{
    /* the game's vtable 0x005D8B38 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)0x005D8B38;
    g_campaignMenu_7B44F0 = 8;
    g_campaignProgress(1) = S4R_GetCampaignProgress(1);
    g_campaignProgress(2) = S4R_GetCampaignProgress(2);
    g_campaignProgress(3) = S4R_GetCampaignProgress(3);
    Open();
    S4R_Log("three races campaign state created, progress %d %d %d", g_campaignProgress(1), g_campaignProgress(2),
            g_campaignProgress(3));
}

CStateCampaign3X3::~CStateCampaign3X3() { engine::IGuiEngine::Current()->CloseDialog(DLG_CAMPAIGN_3X3); }

void CStateCampaign3X3::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_CAMPAIGN_3X3, S4R_Campaign3X3DialogProc); }

bool CStateCampaign3X3::Run()
{
    RenderMenu(g_campaignRenderInit, g_campaignLastRender);
    return true;
}

bool CStateCampaign3X3::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_3X3_BACK);
        return true;
    case CMD_3X3_MISSION: {
        int campaign = ev->lParam == 0 ? 1 : ev->lParam == 1 ? 2 : ev->lParam == 2 ? 3 : 1;
        S4R_Log("campaign %d mission %d chosen", campaign, ev->wParam + 1);
        CGameStateHandler::PushStateInlined(STATE_BRIEFING, (int)(ev->wParam << 16 | campaign));
        break;
    }
    case CMD_3X3_BACK:
        CGameStateHandler::PushStateInlined(STATE_LOCAL_TYPE, 0);
        break;
    default:
        return false;
    }
    g_stateListChanged = 1;
    return true;
}

static void SetDialog8Text(int ctrl, int textId) { engine::IGuiEngine::Current()->SetText(DLG_CAMPAIGN_3X3, ctrl, resources::CTextManager::Current()->GetText(textId)); }

/* missions 2 and 3 of a row are disabled until the ones before are won */
static void EnableMissions(int progress, int second, int third)
{
    if (progress == 0) {
        engine::IGuiEngine::Current()->EnableControl(DLG_CAMPAIGN_3X3, second, false);
        engine::IGuiEngine::Current()->EnableControl(DLG_CAMPAIGN_3X3, third, false);
    } else if (progress == 1) {
        engine::IGuiEngine::Current()->EnableControl(DLG_CAMPAIGN_3X3, third, false);
    }
}

void CC_CDECL S4R_InitCampaign3X3Dialog()
{
    if (!resources::CTextManager::Current())
        return;
    SetDialog8Text(0x7F4, 0x914);
    SetDialog8Text(0x7F6, 0x837); /* row 1: Vikings */
    SetDialog8Text(0x7F7, 0x838);
    SetDialog8Text(0x7F8, 0x839);
    SetDialog8Text(0x7F9, 0x7F4); /* row 2: Mayas */
    SetDialog8Text(0x7FA, 0x7F5);
    SetDialog8Text(0x7FB, 0x7F6);
    SetDialog8Text(0x7FC, 0x811); /* row 0: Romans */
    SetDialog8Text(0x7FD, 0x812);
    SetDialog8Text(0x7FE, 0x813);
    EnableMissions(g_campaignProgress(1), 0x7FD, 0x7FE);
    EnableMissions(g_campaignProgress(3), 0x7FA, 0x7FB);
    EnableMissions(g_campaignProgress(2), 0x7F7, 0x7F8);
}

bool CC_CDECL S4R_Campaign3X3DialogProc(int event, int ctrl, int param)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitCampaign3X3Dialog(); break;
    /* bug of the original kept: bit 16 of `param`, not of `ctrl` as in dialogs 0, 7 and 0xD */
    case GUI_EVENT_HOVER:       S4R_GuiSound(param & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK: {
        unsigned i = (unsigned)(ctrl & 0xFFFF) - 0x7F5;
        if (i > 9)
            break;
        S4R_GuiSound(2);
        if (i == 0)
            S4R_SendCommand(CMD_3X3_BACK);
        else /* 0x7F6.. rows of three missions: lParam 1, 2, 0 */
            S4R_SendCommand(CMD_3X3_MISSION, (i - 1) % 3, i <= 3 ? 1 : i <= 6 ? 2 : 0);
        break;
    }
    }
    return true;
}

S4R_STATE_THUNKS(CStateCampaign3X3)
