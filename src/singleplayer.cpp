/*
 * singleplayer.cpp - the single-player menus up to the start of a campaign mission, and the
 * statistics shown after a game
 *
 *   CStateLocalType     0x4D4560  "Single Player" screen: campaign / free game, AI level (dialog 7)
 *   CStateCampaign3X3   0x4C2A10  "The Three Races Campaign": 3 races x 3 missions (dialog 8)
 *   CStateBriefing      0x4C0EB0  mission briefing; OK loads the map and starts the game (dialog 0xA)
 *   CStateEndStatistic  0x4C3ED0  statistics after a game (dialog 0xD, details dialog 0x15)
 *   0x4E9470            campaign progress stored in Config\MiscData2.cfg
 *
 * The states that follow (CStateGame 0x4C4850, the message box 0x4DC020, the Dark Tribe campaign
 * 0x4C2DF0, ...) are still original. Commands are CEvn_Event types sent by the dialog procedures
 * to the current state.
 */
#include "s4.h"

#define DLG_LOCAL_TYPE    7
#define DLG_CAMPAIGN_3X3  8
#define DLG_BRIEFING      0x0A
#define DLG_END_STATISTIC 0x0D
#define DLG_ERROR         0x14
#define DLG_STAT_DETAILS  0x15

/* commands (CEvn_Event::type) */
#define EV_KEY_B                 0x0B /* keyboard events: wParam = virtual key */
#define EV_KEY_D                 0x0D
#define VK_ESC                   0x1B
#define CMD_LT_CAMPAIGN_DARK     0x60
#define CMD_LT_CAMPAIGN_3X3      0x61
#define CMD_LT_FREE_GAME         0x62
#define CMD_LT_BACK              0x63
#define CMD_3X3_MISSION          0x66 /* wParam = mission 0..2, lParam = row 0 Romans, 1 Vikings, 2 Mayas */
#define CMD_3X3_BACK             0x67
#define CMD_BRIEFING_BACK        0x70
#define CMD_BRIEFING_OK          0x71
#define CMD_CLOSE_ERROR          0x72
#define CMD_BRIEFING_GUI_CLOSED  0x78
#define CMD_STAT_DETAILS         0x73 /* wParam = page 1..8 */
#define CMD_STAT_CLOSE           0x74
#define CMD_STAT_DETAILS_CLOSE   0x75
#define CMD_STAT_ESC             0x5D

/* ------------------------------------------------------------------------ */
/* game data used here                                                       */
/* ------------------------------------------------------------------------ */
#define g_localAILevel          GAME_VAR(int, 0x007B874C)  /* AI level chosen on dialog 7, saved on leaving */
#define g_localTypeRenderInit   GAME_VAR(uint8_t, 0x007B8752)
#define g_localTypeLastRender   GAME_VAR(DWORD, 0x007B8740)

#define g_campaignMenu_7B44F0   GAME_VAR(int, 0x007B44F0)  /* set to 8 by CStateCampaign3X3, meaning unknown */
#define g_campaignProgress(n)   GAME_VAR(int, 0x007B44F4 + 4 * (n)) /* n = 1..3: missions won per race */
#define g_campaignRenderInit    GAME_VAR(uint8_t, 0x007B4558)
#define g_campaignLastRender    GAME_VAR(DWORD, 0x007B455C)

#define g_briefingIsCampaign    GAME_VAR(uint8_t, 0x007B4424)
#define g_briefingPictureShown  GAME_VAR(uint8_t, 0x007B4425)
#define g_briefingRenderInit    GAME_VAR(uint8_t, 0x007B442A)
#define g_briefingLastRender    GAME_VAR(DWORD, 0x007B43D0)
#define g_briefingTitle         (*(MsvcString *)0x007B43DC) /* control 0x814 */
#define g_briefingText          (*(MsvcString *)0x007B43EC) /* scrolling text */
#define g_briefingSubtitle      (*(MsvcString *)0x007B43FC) /* control 0x815 */
#define g_briefingPictureText   (*(MsvcString *)0x007B440C) /* control 0x80A, shown with the picture */
#define g_briefingCampaign      GAME_VAR(int, 0x007B441C)
#define g_briefingMission       GAME_VAR(int, 0x007B4420)
/* std::string formats built by static initializers (0x4C0F20, 0x4C1120), index campaign - 1:
   "Map\Campaign\roman%02i.map"..., "Snd\Campaign\roman%02i.mp3"... */
#define g_campaignMapFormat     ((MsvcString *)0x007B4430)
#define g_campaignSpeechFormat  ((MsvcString *)0x007B4490)
#define g_briefingImages        ((const int *)0x005FD844)  /* [campaign * 12 + mission] */
/* text ids per campaign (1..4), [mission]: subtitle, text, picture text, title */
static const int *const kBriefingTextIds[4][4] = {
    {(const int *)0x00651C58, (const int *)0x00651C64, (const int *)0x00651C70, (const int *)0x00651C7C},
    {(const int *)0x00651C88, (const int *)0x00651C94, (const int *)0x00651CA0, (const int *)0x00651CAC},
    {(const int *)0x00651CB8, (const int *)0x00651CC4, (const int *)0x00651CD0, (const int *)0x00651CDC},
    {(const int *)0x00651CE8, (const int *)0x00651D18, (const int *)0x00651D48, (const int *)0x00651D78},
};

#define g_statRenderInit        GAME_VAR(uint8_t, 0x007B4580)
#define g_statLastRender        GAME_VAR(DWORD, 0x007B4584)
#define g_statDetailsOpen       GAME_VAR(int, 0x007B458C)
#define g_statMode_A161B2       GAME_VAR(uint8_t, 0x00A161B2) /* set by the 0xA18 / 0xA19 buttons */
#define g_pObj_653FA8           GAME_VAR(void *, 0x00653FA8)

/* the scrolling text box of the briefing (object at 0xA0A548) */
#define g_briefingScroller      ((void *)0x00A0A548)
#define FUN_00572b30_Scroller_SetText  ((void (CC_THISCALL *)(void *, const char *))0x00572B30)
#define FUN_005727a0_Scroller_Up       ((void (CC_THISCALL *)(void *))0x005727A0)
#define FUN_005727e0_Scroller_Down     ((void (CC_THISCALL *)(void *))0x005727E0)

#define FUN_004e98c0_Decrypt           ((void (CC_CDECL *)(void *, int))0x004E98C0)
#define FUN_004e99d0_Crc               ((unsigned (CC_CDECL *)(const void *, int))0x004E99D0)
#define FUN_00587ea0_GfxManager        ((void (CC_THISCALL *)(void *, int))0x00587EA0)
#define FUN_00583f40_GfxManager        ((void (CC_THISCALL *)(void *, int, int, int, int))0x00583F40)
#define FUN_004d0670                   ((bool (CC_CDECL *)(void))0x004D0670)
#define FUN_004ee590_GameSettings_LoadMap \
    ((bool (CC_THISCALL *)(void *, MsvcString, int, int, int, int, int, int, int, int, int))0x004EE590)
#define FUN_0057b320_GetLocalAddress   ((unsigned (CC_THISCALL *)(void *))0x0057B320)
#define FUN_004bdae0_GetPlayerName     ((MsvcWString * (CC_CDECL *)(MsvcWString *))0x004BDAE0) /* returns std::wstring */
#define FUN_004cf690_DrawMinimap       ((void (CC_CDECL *)(void *, uint16_t *, unsigned, int, int))0x004CF690)
#define FUN_005413e0_InitStatistic     ((void (CC_CDECL *)(void))0x005413E0)
#define FUN_00540cf0_UpdateStatistic   ((void (CC_CDECL *)(void))0x00540CF0)
#define FUN_00535c60_InitStatDetails   ((void (CC_CDECL *)(int))0x00535C60)
#define StatDetailsDialogProc          ((GuiDialogProc)0x00538AF0) /* dialog 0x15 */

/* delete g_gameSettings (inlined: ~CGameSettings + operator delete) */
static void DeleteGameSettings()
{
    char *gs = g_gameSettings;
    if (gs) {
        FUN_004edf10_GameSettings_dtor(gs);
        game_delete(gs);
        g_gameSettings = NULL;
    }
}

/* Run of the menu states: render the GUI at most every 30 ms (function-static timer) */
static void RenderMenu(uint8_t &init, DWORD &last)
{
    if (!(init & 1)) {
        init |= 1;
        last = timeGetTime();
    }
    if (last + 30 < timeGetTime()) {
        last = timeGetTime();
        g_pGuiEngine->RenderGui();
        g_pGfxEngine->RenderFrame(false, false);
        g_pGfxEngine->ShowFrame();
    }
}

static void SetGuiModeIfNeeded()
{
    if (!g_pGfxEngine || !g_pGfxEngine->IsGuiMode())
        FUN_004ecc90_SetGuiGfxMode(-1);
}

static void SetTooltip(int param) { g_pGuiEngine->SetTooltip(param == -1 ? g_emptyText : g_pTextManager->GetText(param)); }
static void SetTooltipExt(int param) { g_pGuiEngine->SetTooltipExt(param == -1 ? g_emptyText : g_pTextManager->GetText(param)); }

/* the error dialog of the start screens (0x14) in place of `dialog`, with `text` */
static void ShowError(int dialog, const char *text)
{
    MSVCP60_Assign(g_networkErrorText, text, (unsigned)strlen(text));
    g_pGuiEngine->CloseDialog(dialog);
    g_pGuiEngine->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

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
    CConfigManager *cfg = g_pConfig;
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
    data[0] = g_pConfig->GetInt(MISCDATA2, (const char *)0x006554FC, 0);
    data[1] = g_pConfig->GetInt(MISCDATA2, (const char *)0x006554F4, 0);
    data[2] = g_pConfig->GetInt(MISCDATA2, (const char *)0x006554EC, 0);
    data[3] = g_pConfig->GetInt(MISCDATA2, (const char *)0x006554E4, 0);
    uint8_t any = 0;
    for (unsigned i = 0; i < 16; i++)
        any |= g_miscData01[i];
    if (!any)
        return 0;

    /* decrypted in place; the CRC is kept in bytes 3, 6, 9 and 14 */
    FUN_004e98c0_Decrypt(g_miscData01, 16);
    unsigned stored = g_miscData01[3] | g_miscData01[6] << 8 | g_miscData01[9] << 16 | (unsigned)g_miscData01[14] << 24;
    g_miscData01[3] = g_miscData01[6] = g_miscData01[9] = g_miscData01[14] = 0;
    if (stored != FUN_004e99d0_Crc(g_miscData01, 16)) {
        S4R_Trace("CGameSettings.cpp: CRC of campaign save invalid !!");
        return 0;
    }
    /* bug of the original kept: n = 0 reads before the data, n >= 25 after it */
    return g_miscData01[4 * (n - 1)];
}

/* ------------------------------------------------------------------------ */
/* CStateLocalType - "Single Player" (dialog 7)                              */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateLocalType::Create(int param) { return new CStateLocalType(param); }

CStateLocalType::CStateLocalType(int)
{
    SetGuiModeIfNeeded();
    g_localAILevel = g_cfgAILevel;
    Open();
    S4R_Log("single player state created");
}

CStateLocalType::~CStateLocalType() { g_pGuiEngine->CloseDialog(DLG_LOCAL_TYPE); }

void CStateLocalType::Open() { g_pGuiEngine->OpenDialog(DLG_LOCAL_TYPE, S4R_LocalTypeDialogProc); }

bool CStateLocalType::Run()
{
    RenderMenu(g_localTypeRenderInit, g_localTypeLastRender);
    return true;
}

bool CStateLocalType::HandleEvent(const CEvn_Event *ev)
{
    GameStateFactory next;
    switch (ev->type) {
    case EV_KEY_D:
        if (ev->wParam == VK_ESC)
            S4R_SendCommand(CMD_LT_BACK);
        return true;
    case CMD_LT_CAMPAIGN_DARK: next = STATE_CAMPAIGN_DARK; break;
    case CMD_LT_CAMPAIGN_3X3:  next = STATE_CAMPAIGN_3X3; break;
    case CMD_LT_FREE_GAME:     next = STATE_LOBBY_MAP_SETTINGS; break;
    case CMD_LT_BACK:          next = STATE_MAIN_MENU; break;
    default:
        return false;
    }
    /* leaving: save a changed AI level */
    if (g_localAILevel != g_cfgAILevel) {
        g_cfgAILevel = g_localAILevel;
        S4R_SaveGameSettings();
    }
    S4R_Log("single player command 0x%X", ev->type);
    if (ev->type == CMD_LT_BACK)
        CGameStateHandler::PushStateInlined(next, 0);
    else
        CGameStateHandler::PushState(next, 0);
    g_stateListChanged = 1;
    return true;
}

void CC_CDECL S4R_InitLocalTypeDialog()
{
    if (!g_pTextManager)
        return;
    g_pGuiEngine->SetText(DLG_LOCAL_TYPE, 0x965, g_pTextManager->GetText(0x378));
    g_pGuiEngine->SetText(DLG_LOCAL_TYPE, 0x962, g_pTextManager->GetText(0x817));
    g_pGuiEngine->ResetRadioGroup(DLG_LOCAL_TYPE, 0x96E);
    g_pGuiEngine->SelectControl(DLG_LOCAL_TYPE, g_localAILevel ? 0x96E : 0x96D, true);
}

bool CC_CDECL S4R_LocalTypeDialogProc(int event, int ctrl, int param)
{
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitLocalTypeDialog(); break;
    case GUI_EVENT_HOVER:       FUN_005723d0_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x960: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_LT_CAMPAIGN_DARK); break;
        case 0x961: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_LT_CAMPAIGN_3X3); break;
        case 0x963: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_LT_BACK); break;
        case 0x964: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_LT_FREE_GAME); break;
        case 0x96D: FUN_005723d0_GuiSound(2); g_localAILevel = 0; break; /* AI level radio buttons */
        case 0x96E: FUN_005723d0_GuiSound(2); g_localAILevel = 1; break;
        }
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* CStateCampaign3X3 - "The Three Races Campaign" (dialog 8)                 */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateCampaign3X3::Create(int param) { return new CStateCampaign3X3(param); }

CStateCampaign3X3::CStateCampaign3X3(int)
{
    g_campaignMenu_7B44F0 = 8;
    g_campaignProgress(1) = S4R_GetCampaignProgress(1);
    g_campaignProgress(2) = S4R_GetCampaignProgress(2);
    g_campaignProgress(3) = S4R_GetCampaignProgress(3);
    Open();
    S4R_Log("three races campaign state created, progress %d %d %d", g_campaignProgress(1), g_campaignProgress(2),
            g_campaignProgress(3));
}

CStateCampaign3X3::~CStateCampaign3X3() { g_pGuiEngine->CloseDialog(DLG_CAMPAIGN_3X3); }

void CStateCampaign3X3::Open() { g_pGuiEngine->OpenDialog(DLG_CAMPAIGN_3X3, S4R_Campaign3X3DialogProc); }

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

static void SetDialog8Text(int ctrl, int textId) { g_pGuiEngine->SetText(DLG_CAMPAIGN_3X3, ctrl, g_pTextManager->GetText(textId)); }

/* missions 2 and 3 of a row are disabled until the ones before are won */
static void EnableMissions(int progress, int second, int third)
{
    if (progress == 0) {
        g_pGuiEngine->EnableControl(DLG_CAMPAIGN_3X3, second, false);
        g_pGuiEngine->EnableControl(DLG_CAMPAIGN_3X3, third, false);
    } else if (progress == 1) {
        g_pGuiEngine->EnableControl(DLG_CAMPAIGN_3X3, third, false);
    }
}

void CC_CDECL S4R_InitCampaign3X3Dialog()
{
    if (!g_pTextManager)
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
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitCampaign3X3Dialog(); break;
    /* bug of the original kept: bit 16 of `param`, not of `ctrl` as in dialogs 0, 7 and 0xD */
    case GUI_EVENT_HOVER:       FUN_005723d0_GuiSound(param & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK: {
        unsigned i = (unsigned)(ctrl & 0xFFFF) - 0x7F5;
        if (i > 9)
            break;
        FUN_005723d0_GuiSound(2);
        if (i == 0)
            S4R_SendCommand(CMD_3X3_BACK);
        else /* 0x7F6.. rows of three missions: lParam 1, 2, 0 */
            S4R_SendCommand(CMD_3X3_MISSION, (i - 1) % 3, i <= 3 ? 1 : i <= 6 ? 2 : 0);
        break;
    }
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* CStateBriefing - mission briefing (dialog 0xA)                            */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateBriefing::Create(int param) { return new CStateBriefing(param); }

/* 0x4C2420: the four briefing texts of a campaign mission */
void CC_CDECL CStateBriefing::SetTexts(int campaign, int mission)
{
    g_briefingCampaign = campaign;
    g_briefingMission  = mission;
    if ((unsigned)(campaign - 1) > 3)
        return;
    const int *const *ids = kBriefingTextIds[campaign - 1];
    g_briefingSubtitle.Assign(g_pTextManager->GetText(ids[0][mission]));
    g_briefingText.Assign(g_pTextManager->GetText(ids[1][mission]));
    g_briefingPictureText.Assign(g_pTextManager->GetText(ids[2][mission]));
    g_briefingTitle.Assign(g_pTextManager->GetText(ids[3][mission]));
}

CStateBriefing::CStateBriefing(int param)
{
    FUN_004f4450_Music_Stop(g_pMusic);
    SetGuiModeIfNeeded();
    m_previewShown = 0;
    m_campaign     = param & 0xFFFF;
    m_mission      = (param >> 16) & 0xFFFF;
    /* dead code of the original kept: campaign 4 is tested on its own, but it is != 0 anyway */
    g_briefingIsCampaign   = m_campaign == 4 ? 1 : m_campaign != 0;
    g_briefingPictureShown = 0;
    if (g_briefingIsCampaign) {
        SetTexts(m_campaign, m_mission);
    } else {
        /* a map chosen elsewhere: the texts come from the game settings */
        g_briefingText.Assign(*(MsvcString *)(g_gameSettings + 0x320));
        g_briefingPictureText.Assign(*(MsvcString *)(g_gameSettings + 0x330));
        g_briefingTitle.Assign(*(MsvcString *)(g_gameSettings + 0x340));
        g_briefingSubtitle.Assign(*(MsvcString *)(g_gameSettings + 0x350));
    }
    Open();
    g_pGfxEngine->SetCursorShape(true, 0);
    S4R_Log("briefing state created, campaign %d mission %d", m_campaign, m_mission + 1);

    if (m_campaign == 0)
        return;
    /* the spoken briefing */
    char path[256];
    crt_snprintf(path, 0xFF, g_campaignSpeechFormat[m_campaign - 1].CStr(), m_mission + 1);
    MsvcString file;
    file.InitEmpty();
    if (!g_pFileSystem->FindFile(&file, path, 0x300004))
        ShowError(DLG_BRIEFING, g_pTextManager->GetText(0x95A));
    else
        FUN_004f37a0_Music_PlaySpeech(g_pMusic, file.CStr(), 100, 0x40);
    file.Free();
}

CStateBriefing::~CStateBriefing() { g_pGuiEngine->CloseDialog(DLG_BRIEFING); }

void CStateBriefing::Open() { S4R_OpenStartScreensWith(DLG_BRIEFING, S4R_BriefingDialogProc); }

/* 0x4C22D0, a copy of 0x4D6050 for dialog 0xA */
bool CStateBriefing::CreateGui(void *guiSet) { return S4R_CreateGuiEngineWith(guiSet, DLG_BRIEFING, S4R_BriefingDialogProc); }

bool CStateBriefing::Run()
{
    if (!(g_briefingRenderInit & 1)) {
        g_briefingRenderInit |= 1;
        g_briefingLastRender = timeGetTime();
    }
    if (!g_briefingIsCampaign && !m_previewShown) {
        ShowPreview(true);
        m_previewShown = 1;
    }
    if (g_briefingLastRender + 30 < timeGetTime()) {
        g_briefingLastRender = timeGetTime();
        g_pGuiEngine->RenderGui();
        g_pGfxEngine->RenderFrame(false, false);
        g_pGfxEngine->ShowFrame();
    }
    return true;
}

/* the minimap of the chosen map in the owner-drawn image 0x81B */
void CStateBriefing::ShowPreview(bool show)
{
    if (!show) {
        g_pGuiEngine->EraseOwnerImage(DLG_BRIEFING, 0x81B);
        return;
    }
    char *gs = g_gameSettings;
    if (!gs || !*(void **)(gs + 0x374))
        return;
    char      rect[16]; /* SGuiRect, not used */
    uint16_t *pixels = NULL;
    unsigned  pitch  = 0;
    g_pGuiEngine->LockOwnerImage(DLG_BRIEFING, 0x81B, rect, &pixels, &pitch);
    if (!pixels)
        return;
    gs = g_gameSettings;
    FUN_004cf690_DrawMinimap(*(void **)(gs + 0x374), pixels, pitch, *(int *)(gs + 0x378), *(int *)(gs + 0x37C));
    g_pGuiEngine->UnlockOwnerImage(DLG_BRIEFING, 0x81B);
}

/* new NetGame object (the local game is a network session with one machine) */
static void *NewNetGame()
{
    if (g_pNetGame) {
        CppDeleteObject(g_pNetGame, 0);
        g_pNetGame = NULL;
    }
    void *net  = game_new(0x18);
    g_pNetGame = net ? FUN_0057c6b0_NetGame_ctor(net, 0) : NULL;
    return g_pNetGame;
}

/* "OK": load the campaign map into new game settings and start the game */
static void StartCampaignMission(int campaign, int mission)
{
    FUN_00587ea0_GfxManager(g_pGfxManager, 1);
    if (!FUN_004d0670()) {
        CGameStateHandler::PushState(STATE_MESSAGE, 0x95E);
        g_stateListChanged = 1;
        return;
    }
    FUN_00583f40_GfxManager(g_pGfxManager, 1, 8, 1, -1);
    void *mem      = game_new(0x4C4);
    g_gameSettings = mem ? FUN_004ed920_GameSettings_ctor(mem) : NULL;

    char path[256];
    crt_snprintf(path, 0xFF, g_campaignMapFormat[campaign - 1].CStr(), mission + 1);
    MsvcString file;
    file.InitEmpty();
    bool loaded = false;
    if (g_pFileSystem->FindFile(&file, path, 0x300004)) {
        MsvcString arg; /* by value: the callee destroys it */
        MSVCP60_CopyCtor(&arg, &file);
        loaded = FUN_004ee590_GameSettings_LoadMap(g_gameSettings, arg, 1, 0, 0, 1, 0, g_localAILevel, -1, 0, 0);
    }
    if (!loaded) {
        ShowError(DLG_BRIEFING, g_pTextManager->GetText(0x95A));
        /* misleading message of the original kept: also when the map was found but not loaded */
        BBSupportTracePrintF(3, "Campaign map '%s' not found!", path);
        g_pGfxEngine->SetCursorShape(true, 0);
        DeleteGameSettings();
        file.Free();
        return;
    }

    char *gs = g_gameSettings;
    if (!gs[0x361] || gs[0x360] == 1) {
        /* bug of the original kept: an English text in the dialog, not one of the text table */
        ShowError(DLG_BRIEFING, "Error reading Campaign Map File!");
        BBSupportTracePrintF(3, "Campaign Map '%s' not Campaign and/or Release Map!", path);
        g_pGfxEngine->SetCursorShape(true, 0);
        DeleteGameSettings();
        file.Free();
        return;
    }

    g_pGuiEngine->EnableEventInput(false);
    char *net = (char *)NewNetGame();
    gs        = g_gameSettings;
    *(int *)(gs + 0x58) = *(int *)(gs + 0x300);
    net = (char *)g_pNetGame;
    *(unsigned *)(g_gameSettings + 0xA4) = net[0xC] ? FUN_0057b320_GetLocalAddress(*(void **)(net + 8)) : 0x0100007F;

    MsvcWString name;
    FUN_004bdae0_GetPlayerName(&name);
    ((MsvcWString *)(g_gameSettings + 0x380))->Assign(name);
    name.Free();

    *(int *)(g_gameSettings + 0x2B4) = campaign;
    *(int *)(g_gameSettings + 0x2B8) = mission;
    *(int *)(g_gameSettings + 0x290) = 3;
    for (int i = 0; i < *(int *)(g_gameSettings + 0x300); i++)
        g_gameSettings[0x1A0 + i] = 0;
    FUN_0057c730_NetGame_Start(g_pNetGame, 1, 1, *(int *)(g_gameSettings + 0x300), NULL);
    S4R_Log("campaign map %s loaded, starting the game", path);
    CGameStateHandler::PushStateInlined(STATE_GAME, 0);
    g_stateListChanged = 1;
    file.Free();
}

bool CStateBriefing::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_BRIEFING_BACK);
        return true;
    case CMD_BRIEFING_BACK:
        FUN_004f4450_Music_Stop(g_pMusic);
        FUN_004f4470_Music_StopSpeech(g_pMusic);
        if (!g_briefingIsCampaign) {
            /* back to the network lobby */
            FUN_0057c730_NetGame_Start(NewNetGame(), 1, 0, 0, NULL);
            CGameStateHandler::PushState(STATE_NETGAME, 1);
            g_stateListChanged = 1;
            FUN_0057d390(0x41B, 0);
            return true;
        }
        DeleteGameSettings();
        CGameStateHandler::PushState(m_campaign == 4 ? STATE_CAMPAIGN_DARK : STATE_CAMPAIGN_3X3, 0);
        g_stateListChanged = 1;
        return true;
    case CMD_BRIEFING_OK:
        FUN_004f4470_Music_StopSpeech(g_pMusic);
        g_pGfxEngine->SetCursorShape(true, 4);
        if (!g_briefingIsCampaign) {
            CGameStateHandler::PushState(STATE_GAME, 0);
            g_stateListChanged = 1;
            return true;
        }
        StartCampaignMission(m_campaign, m_mission);
        return true;
    case CMD_CLOSE_ERROR:
        g_pGuiEngine->CloseDialog(DLG_ERROR);
        Open();
        return true;
    case CMD_BRIEFING_GUI_CLOSED:
        m_previewShown = 0;
        return true;
    default:
        return false;
    }
}

void CC_CDECL S4R_InitBriefingDialog()
{
    g_pGuiEngine->SetControlVisibility(DLG_BRIEFING, 0x818, false);
    FUN_00572b30_Scroller_SetText(g_briefingScroller, g_briefingText.CStr());
    if (!g_pTextManager)
        return;
    g_pGuiEngine->SetText(DLG_BRIEFING, 0x806, g_pTextManager->GetText(0x370));
    g_pGuiEngine->SetText(DLG_BRIEFING, 0x814, g_briefingTitle.CStr());
    g_pGuiEngine->SetText(DLG_BRIEFING, 0x815, g_briefingSubtitle.CStr());
    g_pGuiEngine->SetControlVisibility(DLG_BRIEFING, 0x81A, false);
    g_pGuiEngine->SetControlVisibility(DLG_BRIEFING, 0x81B, false);
    g_pGuiEngine->SetImages(DLG_BRIEFING, 0x81A, g_briefingImages[g_briefingCampaign * 12 + g_briefingMission], 0);
    g_pGuiEngine->SetText(DLG_BRIEFING, 0x80A, g_emptyText);
}

bool CC_CDECL S4R_BriefingDialogProc(int event, int ctrl, int param)
{
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitBriefingDialog(); break;
    /* bug of the original kept: bit 16 of `param`, as in dialog 8 */
    case GUI_EVENT_HOVER:       FUN_005723d0_GuiSound(param & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0)
            FUN_005727a0_Scroller_Up(g_briefingScroller);
        else if (delta < 0)
            FUN_005727e0_Scroller_Down(g_briefingScroller);
        break;
    }
    case GUI_EVENT_CLOSE:
        S4R_SendCommand(CMD_BRIEFING_GUI_CLOSED);
        break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x807: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_BRIEFING_BACK); break;
        case 0x808: FUN_005723d0_GuiSound(2); S4R_SendCommand(CMD_BRIEFING_OK); break;
        case 0x816: FUN_005727a0_Scroller_Up(g_briefingScroller); break; /* scroll buttons: no click sound */
        case 0x817: FUN_005727e0_Scroller_Down(g_briefingScroller); break;
        case 0x819: { /* check box: show the picture (campaign) or the minimap, with its text */
            bool on = (ctrl >> 16) & 1;
            g_pGuiEngine->SetText(DLG_BRIEFING, 0x80A, on ? g_briefingPictureText.CStr() : g_emptyText);
            if (!g_briefingIsCampaign) {
                g_pGuiEngine->SetControlVisibility(DLG_BRIEFING, 0x81B, on);
                g_briefingPictureShown = on;
            } else {
                g_pGuiEngine->SetControlVisibility(DLG_BRIEFING, 0x81A, on);
            }
            break;
        }
        }
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* CStateEndStatistic - statistics after a game (dialog 0xD)                 */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateEndStatistic::Create(int param) { return new CStateEndStatistic(param); }

CStateEndStatistic::CStateEndStatistic(int)
{
    SetGuiModeIfNeeded();
    Open();
    g_pGfxEngine->SetCursorShape(true, 0);
    S4R_Log("end statistic state created");
    MsvcString music;
    music.InitEmpty();
    if (g_pFileSystem->FindFile(&music, "Snd\\Romans*.mp3", 0x20001))
        FUN_004f43d0_Music_Play(g_pMusic, 5, 4, music.CStr());
    else
        FUN_004f4450_Music_Stop(g_pMusic);
    music.Free();
}

CStateEndStatistic::~CStateEndStatistic() { g_pGuiEngine->CloseDialog(DLG_END_STATISTIC); }

void CStateEndStatistic::Open() { S4R_OpenStartScreensWith(DLG_END_STATISTIC, S4R_EndStatisticDialogProc); }

/* 0x4C4680, a copy of 0x4D6050 for dialog 0xD */
bool CStateEndStatistic::CreateGui(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, DLG_END_STATISTIC, S4R_EndStatisticDialogProc);
}

bool CStateEndStatistic::Run()
{
    RenderMenu(g_statRenderInit, g_statLastRender);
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
            S4R_SendCommand(g_statDetailsOpen == 1 ? CMD_STAT_DETAILS_CLOSE : CMD_STAT_CLOSE);
        return true;
    case CMD_STAT_DETAILS:
        g_pGuiEngine->CloseDialog(DLG_END_STATISTIC);
        g_pGuiEngine->OpenDialog(DLG_STAT_DETAILS, StatDetailsDialogProc);
        FUN_00535c60_InitStatDetails(ev->wParam);
        g_statDetailsOpen = 1;
        return true;
    case CMD_STAT_CLOSE: /* on to the next state in the list */
        S4R_Log("end statistic closed");
        g_stateListChanged = 1;
        return true;
    case CMD_STAT_DETAILS_CLOSE:
        g_pGuiEngine->CloseDialog(DLG_STAT_DETAILS);
        g_pGuiEngine->OpenDialog(DLG_END_STATISTIC, S4R_EndStatisticDialogProc);
        g_statDetailsOpen = 0;
        return true;
    default:
        return false;
    }
}

bool CC_CDECL S4R_EndStatisticDialogProc(int event, int ctrl, int param)
{
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:
        g_statMode_A161B2 = 1;
        FUN_005413e0_InitStatistic();
        g_pGuiEngine->SelectControl(DLG_END_STATISTIC, 0xA19, true);
        break;
    case GUI_EVENT_HOVER:       FUN_005723d0_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK: {
        int id = ctrl & 0xFFFF;
        if (id == 0xA07) {
            FUN_005723d0_GuiSound(2);
            S4R_SendCommand(CMD_STAT_CLOSE);
        } else if (id >= 0xA08 && id <= 0xA0F) {
            FUN_005723d0_GuiSound(2);
            S4R_SendCommand(CMD_STAT_DETAILS, id - 0xA07);
        } else if (id == 0xA18 || id == 0xA19) {
            g_statMode_A161B2 = id == 0xA19;
            FUN_00540cf0_UpdateStatistic();
        } else if (id == 0xA71) {
            FUN_005723d0_GuiSound(2);
            const char *text = g_pGuiEngine->GetText(DLG_END_STATISTIC, 0xA65);
            MsvcString  s;
            s.InitEmpty();
            ((void (CC_THISCALL *)(void *, const char *, MsvcString *))VFUNC(g_pObj_65D6D0, 9))(g_pObj_65D6D0, text, &s);
            ((void (CC_THISCALL *)(void *, MsvcString *))VFUNC(g_pObj_653FA8, 0))(g_pObj_653FA8, &s);
            s.Free();
        }
        break;
    }
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* hook entry points                                                         */
/* ------------------------------------------------------------------------ */
#define S4R_STATE_THUNKS(C)                                                                     \
    C *CC_THISCALL S4R_##C##_ctor(C *self, int param) { return new (self) C(param); }           \
    void CC_THISCALL S4R_##C##_dtor(C *self) { self->C::~C(); }                                 \
    C *CC_THISCALL S4R_##C##_DeletingDtor(C *self, int flags)                                   \
    {                                                                                           \
        self->C::~C();                                                                          \
        if (flags & 1)                                                                          \
            operator delete(self);                                                              \
        return self;                                                                            \
    }                                                                                           \
    bool CC_THISCALL S4R_##C##_Run(C *self) { return self->C::Run(); }                          \
    bool CC_THISCALL S4R_##C##_HandleEvent(C *self, const CEvn_Event *ev) { return self->C::HandleEvent(ev); } \
    void CC_THISCALL S4R_##C##_Open(C *self) { self->C::Open(); }

S4R_STATE_THUNKS(CStateLocalType)
S4R_STATE_THUNKS(CStateCampaign3X3)
S4R_STATE_THUNKS(CStateBriefing)
S4R_STATE_THUNKS(CStateEndStatistic)

void CC_THISCALL S4R_CStateBriefing_ShowPreview(CStateBriefing *self, bool show) { self->ShowPreview(show); }
bool CC_THISCALL S4R_CStateBriefing_CreateGui(CStateBriefing *self, void *guiSet) { return self->CreateGui(guiSet); }
bool CC_THISCALL S4R_CStateEndStatistic_CreateGui(CStateEndStatistic *self, void *guiSet) { return self->CreateGui(guiSet); }
