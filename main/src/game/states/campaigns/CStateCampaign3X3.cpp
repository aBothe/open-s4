/**
 * @file CStateCampaign3X3.cpp
 * @brief CGameStateHandler, CStateCampaign3X3
 * @details
 *   CStateCampaign3X3, "The Three Races Campaign" (dialog 8), and the campaign progress stored in Config\MiscData2
 */

/*
 * CStateCampaign3X3.cpp - CStateCampaign3X3, "The Three Races Campaign" (dialog 8), and the campaign progress stored in Config\MiscData2.cfg (0x4E9470)
 */
#include "engine/ExeImage.hpp"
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
#include "game/states/CStateBriefing.hpp"
#include "game/states/CStateLocalType.hpp"

using config::CConfigManager;
using engine::CEvn_Event;
using ::game::states::CGameState;
using ::game::CGameStateHandler;
using ::game::states::campaigns::CStateCampaign3X3;

/* ------------------------------------------------------------------------ */
/* 0x4E9470 - campaign progress                                              */
/* ------------------------------------------------------------------------ */

static inline const char * MiscData2Section() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00655514)); } /* "MISCDATA2": the config section of the campaign data */

/* Campaigns 1-4: a byte each in Data01..04 (encrypted, with a CRC), 5-9 / 11-16 / 17-20: 4 bits
   each in Data05 / Data06 / Data07, 10: bit 31 of Data05 (set when the campaigns 5-9 are won),
   21-24: always 15. */
int CC_CDECL S4R_GetCampaignProgress(int n)
{
    CConfigManager *cfg = config::CConfigManager::Current();
    if (n >= 5 && n < 11) {
        CStateCampaign3X3::MiscData05() = cfg->GetInt(MiscData2Section(), CStateCampaign3X3::Data05Key(), 0);
        if (n == 10)
            return (unsigned)CStateCampaign3X3::MiscData05() >> 31;
        return ((unsigned)CStateCampaign3X3::MiscData05() >> (4 * n - 20)) & 0xF;
    }
    if (n >= 11 && n < 17) {
        CStateCampaign3X3::MiscData06() = cfg->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x0065550C), 0);
        return ((unsigned)CStateCampaign3X3::MiscData06() >> (4 * n - 44)) & 0xF;
    }
    if (n >= 17 && n < 21) {
        CStateCampaign3X3::MiscData07() = cfg->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x00655504), 0);
        return ((unsigned)CStateCampaign3X3::MiscData07() >> (4 * n - 68)) & 0xF;
    }
    if (n >= 21 && n < 25)
        return 0xF;

    int *data = (int *)CStateCampaign3X3::MiscData01();
    data[0] = config::CConfigManager::Current()->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x006554FC), 0);
    data[1] = config::CConfigManager::Current()->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x006554F4), 0);
    data[2] = config::CConfigManager::Current()->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x006554EC), 0);
    data[3] = config::CConfigManager::Current()->GetInt(MiscData2Section(), (const char *)EXE_ADDRESS(0x006554E4), 0);
    uint8_t any = 0;
    for (unsigned i = 0; i < 16; i++)
        any |= CStateCampaign3X3::MiscData01()[i];
    if (!any)
        return 0;

    /* decrypted in place; the CRC is kept in bytes 3, 6, 9 and 14 */
    S4R_MapDecrypt(CStateCampaign3X3::MiscData01(), 16);
    unsigned stored = CStateCampaign3X3::MiscData01()[3] | CStateCampaign3X3::MiscData01()[6] << 8 | CStateCampaign3X3::MiscData01()[9] << 16 | (unsigned)CStateCampaign3X3::MiscData01()[14] << 24;
    CStateCampaign3X3::MiscData01()[3] = CStateCampaign3X3::MiscData01()[6] = CStateCampaign3X3::MiscData01()[9] = CStateCampaign3X3::MiscData01()[14] = 0;
    if (stored != util::Crc32::Checksum16(CStateCampaign3X3::MiscData01(), 16)) {
        S4R_Trace("CGameSettings.cpp: CRC of campaign save invalid !!");
        return 0;
    }
    /* bug of the original kept: n = 0 reads before the data, n >= 25 after it */
    return CStateCampaign3X3::MiscData01()[4 * (n - 1)];
}

/* 0x4E9640 (cdecl, two arguments; ret 0; no caller reads eax): the missions won of a campaign are stored. A lower value
   than the stored one is traced and stored all the same. 5-9 / 11-16 / 17-20: 4 bits in Data05 / Data06 / Data07; 10:
   bit 31 of Data05, only when missionsWon is not 0; every other number: a byte in Data01..04, with the CRC in bytes
   3, 6, 9 and 14 and the 16 bytes encrypted again. When a write of 5-9 leaves every one of them at its full value
   (Data05 without bit 31 == 0x33555), the function goes on with campaign 10, value 1.
   bug of the original kept: a campaign number below 1 or above 4 in the last branch writes outside the 16 bytes; the
   bytes of Data01..04 are not decrypted here when nothing read them before (the getter call decrypts them only for a
   campaign that reaches that branch). */
void CC_CDECL CStateCampaign3X3::SetCampaignProgress(int campaign, int missionsWon)
{
    const char *const path = (const char *)EXE_ADDRESS(0x00655528); /* "Config\MiscData2.cfg" */
    auto write = [](const char *key, const int &value) {
        void *entry = CConfigManager::Current()->GetEntry(MiscData2Section(), key);
        ((void (CC_THISCALL *)(void *, int))VFUNC(entry, 8))(entry, value); /* value is read after the lookup */
    };
    for (;;) {
        const int current = S4R_GetCampaignProgress(campaign);
        if (current > missionsWon)
            S4R_Trace((const char *)EXE_ADDRESS(0x00655540), current, missionsWon, campaign);

        if (campaign >= 5 && campaign < 11) {
            if (campaign == 10) {
                if (missionsWon == 0)
                    return;
                CStateCampaign3X3::MiscData05() = (int)((unsigned)CStateCampaign3X3::MiscData05() | 0x80000000u);
                write(CStateCampaign3X3::Data05Key(), CStateCampaign3X3::MiscData05());
                break;
            }
            const int shift = 4 * campaign - 20;
            CStateCampaign3X3::MiscData05() = (int)(((unsigned)CStateCampaign3X3::MiscData05() & ~(0xFu << shift)) | ((unsigned)missionsWon << shift));
            write(CStateCampaign3X3::Data05Key(), CStateCampaign3X3::MiscData05());
            CConfigManager::Current()->Save(MiscData2Section(), path);
            if (((unsigned)CStateCampaign3X3::MiscData05() & 0x7FFFFFFFu) != 0x33555)
                return;
            missionsWon = 1;
            campaign = 10;
            continue;
        }
        if (campaign >= 11 && campaign < 17) {
            const int shift = 4 * campaign - 44;
            CStateCampaign3X3::MiscData06() = (int)(((unsigned)CStateCampaign3X3::MiscData06() & ~(0xFu << shift)) | ((unsigned)missionsWon << shift));
            write((const char *)EXE_ADDRESS(0x0065550C), CStateCampaign3X3::MiscData06());
            break;
        }
        if (campaign >= 17 && campaign < 21) {
            const int shift = 4 * campaign - 68;
            CStateCampaign3X3::MiscData07() = (int)(((unsigned)CStateCampaign3X3::MiscData07() & ~(0xFu << shift)) | ((unsigned)missionsWon << shift));
            write((const char *)EXE_ADDRESS(0x00655504), CStateCampaign3X3::MiscData07());
            break;
        }

        /* the byte of campaign n is at 4 * (n - 1) of the 16 bytes */
        ((uint8_t *)EXE_ADDRESS(0x007B8D0C))[campaign * 4] = (uint8_t)missionsWon;
        const unsigned crc = S4R_Crc16Swapped(CStateCampaign3X3::MiscData01(), 16);
        CStateCampaign3X3::MiscData01()[3] = (uint8_t)crc;
        CStateCampaign3X3::MiscData01()[6] = (uint8_t)(crc >> 8);
        CStateCampaign3X3::MiscData01()[9] = (uint8_t)(crc >> 16);
        CStateCampaign3X3::MiscData01()[14] = (uint8_t)(crc >> 24);
        S4R_MapDecrypt(CStateCampaign3X3::MiscData01(), 16);
        const int *data = (const int *)CStateCampaign3X3::MiscData01();
        write((const char *)EXE_ADDRESS(0x006554FC), data[0]);
        write((const char *)EXE_ADDRESS(0x006554F4), data[1]);
        write((const char *)EXE_ADDRESS(0x006554EC), data[2]);
        write((const char *)EXE_ADDRESS(0x006554E4), data[3]);
        break;
    }
    CConfigManager::Current()->Save(MiscData2Section(), path);
}

CGameState *CC_CDECL CStateCampaign3X3::Create(int param) { return new CStateCampaign3X3(param); }

CStateCampaign3X3::CStateCampaign3X3(int)
{
    /* the game's vtable 0x005D8B38 replaces the compiled one: the game's dynamic_cast reads the RTTI locator at vptr[-1] (see CStateMDRandomMapParameters) */
    *(void **)this = (void *)EXE_ADDRESS(0x005D8B38);
    ::game::states::campaigns::SCampaignMenuState::MenuId() = 8;
    ::game::states::campaigns::SCampaignMenuState::Progress(1) = S4R_GetCampaignProgress(1);
    ::game::states::campaigns::SCampaignMenuState::Progress(2) = S4R_GetCampaignProgress(2);
    ::game::states::campaigns::SCampaignMenuState::Progress(3) = S4R_GetCampaignProgress(3);
    Open();
    S4R_Log("three races campaign state created, progress %d %d %d", ::game::states::campaigns::SCampaignMenuState::Progress(1), ::game::states::campaigns::SCampaignMenuState::Progress(2),
            ::game::states::campaigns::SCampaignMenuState::Progress(3));
}

CStateCampaign3X3::~CStateCampaign3X3() { engine::IGuiEngine::Current()->CloseDialog(DLG_CAMPAIGN_3X3); }

void CStateCampaign3X3::Open() { engine::IGuiEngine::Current()->OpenDialog(DLG_CAMPAIGN_3X3, S4R_Campaign3X3DialogProc); }

bool CStateCampaign3X3::Run()
{
    RenderMenu(CStateCampaign3X3::RenderInit(), CStateCampaign3X3::LastRender());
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
        CGameStateHandler::PushStateInlined(&::game::states::campaigns::CStateBriefing::Create, (int)(ev->wParam << 16 | campaign));
        break;
    }
    case CMD_3X3_BACK:
        CGameStateHandler::PushStateInlined(&::game::states::campaigns::CStateLocalType::Create, 0);
        break;
    default:
        return false;
    }
    ::game::CGameStateHandler::StateListChanged() = 1;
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
    EnableMissions(::game::states::campaigns::SCampaignMenuState::Progress(1), 0x7FD, 0x7FE);
    EnableMissions(::game::states::campaigns::SCampaignMenuState::Progress(3), 0x7FA, 0x7FB);
    EnableMissions(::game::states::campaigns::SCampaignMenuState::Progress(2), 0x7F7, 0x7F8);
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
