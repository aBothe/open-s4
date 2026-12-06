/*
 * menustate.cpp - CStateMainMenu, the main menu game state, and the dialogs it drives
 *
 *   0x4D4A40  factory of the main menu state (the state list stores this function)
 *   0x4D4AA0  constructor: music volume, GUI mode, open the start screens, jump to a sub-menu,
 *             or (parameter 5) start a multiplayer web game described in netgame.ini
 *   0x4D5130  scalar deleting destructor, 0x4D5150 destructor
 *   0x4D51A0  event handler: the menu commands sent by the main screen buttons
 *   0x4D5940  Run: renders the GUI at most every 30 ms
 *   0x4D59C0  load "Menu\GUISetStartscreens.dat" once, create the GUI engine or reopen dialog 0
 *   0x540420  dialog procedure of the main screen (dialog 0)
 *   0x53D8F0  initialise the game setup dialog (texts, add-on checkbox)
 *   0x532E70  fill the session list of the multiplayer lobby (dialog 2)
 *
 * The constructor and 0x4D59C0 use BaseLib's file classes, which the compiler
 * inlined. Here those objects are laid out byte for byte (CFile/CFileEx
 * in s4.h) and the out-of-line member functions of the game are called on them.
 * The C++ exception bookkeeping of the original (destroying the locals when a
 * file function throws) is not reproduced: an exception passes through these
 * frames to the caller's handler, and only the temporary strings leak.
 */
#include "s4.h"

#define DLG_MAIN         0
#define DLG_LOBBY        2
#define DLG_SETUP_SINGLE 0x12
#define DLG_ERROR        0x14

/* menu commands (CEvn_Event::type) */
#define CMD_KEY            0x0D
#define CMD_SINGLE_PLAYER  0x2B
#define CMD_MULTIPLAYER    0x2C
#define CMD_EXIT           0x2D
#define CMD_LOAD_GAME      0x2E
#define CMD_TUTORIAL       0x2F
#define CMD_CREDITS        0x31
#define CMD_MANUAL         0x32
#define CMD_TIPS           0x33
#define CMD_CLOSE_ERROR    0x72
#define CMD_MISSIONCD      0x1B59
#define CMD_ADDON          0x1F41
#define CMD_MISSIONCD2     0x2329
#define CMD_MISSIONCD3     0x251D

/* ------------------------------------------------------------------------ */
/* 0x4D59C0 - start screens GUI set and GUI engine                          */
/* ------------------------------------------------------------------------ */

/* CFileEx f; (inlined constructor) */
static void FileEx_Construct(CFileEx *f)
{
    f->vbptr     = VBTBL_CFileEx;
    f->vbaseVptr = VTBL_IFileEx;
    f->file.vptr = VTBL_IFile_base;
    f->file.name.Init("test");
    f->file.delimiters.allocator = 0;
    MSVCP60_Tidy(&f->file.delimiters, false);
    f->file.field2c = 0;
    f->file.vptr    = VTBL_CFile;
    f->file.field14 = 1;
    MSVCP60_Assign(&f->file.delimiters, " /\n\r\t", 5);

    int vb = f->vbptr[1]; /* offset of the virtual base IFileEx from vbptr (0x20) */
    f->file.vptr = VTBL_CFileEx;
    *(const void **)((char *)&f->vbptr + vb) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + vb - 4)     = vb - 0x20; /* vtordisp */
    f->file.field14 = 1;
    f->field44      = 0;
    f->field48      = 0;
    f->flag38       = 0;
    f->flag39       = 0;
    f->file.field2c = 0;
    f->field40      = 0;
    f->field34      = 0;
}

static void *FileEx_Base(CFileEx *f) { return (char *)&f->vbptr + f->vbptr[1]; }

/* ~CFileEx() (inlined destructor) */
static void FileEx_Destruct(CFileEx *f)
{
    int vb = f->vbptr[1];
    f->file.vptr = VTBL_CFileEx;
    *(const void **)((char *)&f->vbptr + vb) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + vb - 4)     = vb - 0x20;
    FUN_0058a2d0_FileEx_Close(FileEx_Base(f), FILEEX_H, 0x92);
    f->file.vptr = VTBL_CFile;
    FUN_005890e0_File_Close(&f->file, FILE_H, 0);
    f->file.delimiters.Free();
    f->file.name.Free();
    f->file.vptr = VTBL_IFile_base;
}

/* first part of 0x4D59C0 (and of its copies 0x4C2030, 0x4C43E0): load the GUI set once */
void S4R_LoadStartScreensGuiSet()
{
    if (!g_pStartScreensGuiSet) {
        CFileEx f;
        FileEx_Construct(&f);
        FUN_00589f90_FileEx_Open(FileEx_Base(&f), "Menu\\GUISetStartscreens.dat", 6, 0, FILEEX_H, 0x5C);
        g_pStartScreensGuiSet = game_new(FUN_0058a2b0_FileEx_GetSize(&f));
        FUN_0058a0e0_FileEx_Read(FileEx_Base(&f), g_pStartScreensGuiSet, 1, FUN_0058a2b0_FileEx_GetSize(&f), FILEEX_H,
                                 0x6E);
        FUN_0058a2d0_FileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
        FileEx_Destruct(&f);
        S4R_Log("start screens GUI set loaded");
    }
}

/* 0x4D59C0 and its copies: the GUI set, then create the GUI engine with `dialog` or open `dialog` */
void S4R_OpenStartScreensWith(int dialog, GuiDialogProc proc)
{
    S4R_LoadStartScreensGuiSet();
    if (!g_pGuiEngine) {
        if (!S4R_CreateGuiEngineWith(g_pStartScreensGuiSet, dialog, proc)) {
            MessageBoxA(g_hMainWnd, "Error initializing User Interface!\nFehler beim Erstellen des User Interfaces!",
                        "S4", MB_ICONWARNING);
            crt_exit(0);
        }
    } else {
        g_pGuiEngine->OpenDialog(dialog, proc);
    }
}

void CC_CDECL S4R_OpenStartScreens() { S4R_OpenStartScreensWith(DLG_MAIN, S4R_MainScreenDialogProc); }

/* ------------------------------------------------------------------------ */
/* 0x4D4A40 / 0x4D4AA0 - creating the main menu state                        */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateMainMenu::Create(int param) { return new CStateMainMenu(param); }

/* Parameter 5: the game was started by a web game launcher that left a netgame.ini.
 * Returns false when the constructor has to return at once (network start failed). */
static bool StartNetGame(void)
{
    void *settings = game_new(0x4C4);
    g_gameSettings = settings ? FUN_004ed920_GameSettings_ctor(settings) : NULL;
    int localPlayerCreator = 0;

    /* CFile f; (inlined constructor) */
    CFile f;
    char     alloc = 0;
    f.vptr        = VTBL_IFile_base;
    f.name.Init("test");
    MSVCP60_CtorAlloc(&f.delimiters, &alloc);
    f.field2c = 0;
    f.vptr    = VTBL_CFile;
    f.field14 = 1;
    MSVCP60_Assign(&f.delimiters, " /\n\r\t", 5);

    MsvcString fileName;
    fileName.Init("netgame.ini");
    FUN_00588ef0_File_Open(&f, &fileName, 5, FILE_H, 0);
    fileName.Free();

    /* like the original: the buffer is neither terminated nor freed */
    char *text = (char *)game_new(FUN_00589090_File_GetSize(&f));
    FUN_00589000_File_Read(&f, text, FUN_00589090_File_GetSize(&f), 1, FILE_H, 0);
    FUN_005890e0_File_Close(&f, FILE_H, 0);
    if (crt_strstr(text, "LocalPlayerCreator=true"))
        localPlayerCreator = 1;

    void *net = game_new(0x18);
    net        = net ? FUN_0057c6b0_NetGame_ctor(net, 1) : NULL;
    g_pNetGame = net;
    bool started = FUN_0057c730_NetGame_Start(net, localPlayerCreator, 0, 0, "netgame.ini");
    S4R_Log("netgame.ini: local player creator %d, network start %s", localPlayerCreator, started ? "ok" : "FAILED");

    if (!started) {
        S4R_Trace("GameHost: Unrecoverable network error while starting network for multiplayer webgame!");
        CGameStateHandler::PushState(STATE_MESSAGE, 0x962);
        GameState back = {STATE_MAIN_MENU, 0};
        FUN_004bf960_StateList_PushBack(g_stateList, &back);
        g_stateListChanged = 1;
    } else {
        uint8_t isHost = *((uint8_t *)net + 4);
        if (g_gameSettings[0x294]) {
            ((void (CC_THISCALL *)(void *))VFUNC(g_pObj_65D6D0, 1))(g_pObj_65D6D0);
            CGameStateHandler::PushState(STATE_NETGAME_LOBBY, isHost);
        } else {
            if (isHost)
                FUN_0057d390(0x41B, 1);
            else
                g_pGfxEngine->SetCursorShape(true, 4);
            CGameStateHandler::PushState(STATE_NETGAME, *((uint8_t *)g_pNetGame + 4));
        }
        g_stateListChanged = 1;
    }

    /* ~CFile() */
    f.vptr = VTBL_CFile;
    FUN_005890e0_File_Close(&f, FILE_H, 0);
    f.delimiters.Free();
    f.name.Free();
    return started;
}

/* sub-menus the state can open right away (constructor parameter) */
static const GameStateFactory kSubMenu[0x12] = {
    NULL,                   /* 0: main screen only */
    STATE_CAMPAIGN_DARK,    /* 1: CStateCampaignDark */
    STATE_CAMPAIGN_3X3,     /* 2: CStateCampaign3X3 */
    STATE_TUTORIAL,         /* 3 */
    NULL,                   /* 4: unknown command */
    NULL,                   /* 5: web game, see StartNetGame */
    (GameStateFactory)0x004D99E0,     /* 6 */
    (GameStateFactory)0x004D9610,     /* 7 */
    (GameStateFactory)0x004DA750,     /* 8 */
    (GameStateFactory)0x004DA2F0,     /* 9 */
    (GameStateFactory)0x004DAB20,     /* 10 */
    (GameStateFactory)0x004BF080,     /* 11 */
    (GameStateFactory)0x004BECB0,     /* 12 */
    (GameStateFactory)0x004C02D0,     /* 13 */
    (GameStateFactory)0x004BFE10,     /* 14 */
    (GameStateFactory)0x004BFA40,     /* 15 */
    STATE_MENU_MISSIONCD2,  /* 16: back to the "New World" menu */
    STATE_MENU_MISSIONCD3,  /* 17: back to the Mission CD 3 menu */
};

CStateMainMenu::CStateMainMenu(int param)
{
    m_keySequence = 0;
    if (g_pMusic) {
        FUN_004f37d0_Music_SetVolume(g_pMusic, g_cfgMusicOn ? g_cfgMusicVolume : 0);
        FUN_004f3840_Music_SetVolume2(g_pMusic, g_cfgSound2On ? g_cfgSound2Volume : 0);
    }
    m_param = param;
    if (!g_pGfxEngine || !g_pGfxEngine->IsGuiMode())
        FUN_004ecc90_SetGuiGfxMode(-1);
    S4R_OpenStartScreens();
    g_pGfxEngine->SetCursorShape(true, 0);
    S4R_Log("main menu state created, parameter %d", param);

    unsigned p = (unsigned)m_param;
    if (p == 5) {
        if (!StartNetGame())
            return; /* bug of the original kept: no menu music, and m_leave stays uninitialised */
    } else if (p > 0x11 || p == 4) {
        S4R_Trace("MainMenu: Unknown Command!!");
    } else if (p != 0) {
        GameState next = {kSubMenu[p], 0};
        FUN_004bf960_StateList_PushBack(g_stateList, &next);
        g_stateListChanged = 1;
    }

    /* menu music: a random "Snd\Romans*.mp3" */
    MsvcString music;
    music.InitEmpty();
    if (g_pFileSystem->FindFile(&music, "Snd\\Romans*.mp3", 0x20001))
        FUN_004f43d0_Music_Play(g_pMusic, 5, 4, music.CStr());
    else
        FUN_004f4450_Music_Stop(g_pMusic);
    m_leave = 0;
    music.Free();
}

/* ------------------------------------------------------------------------ */
/* 0x4D5130 / 0x4D5150 - destruction                                         */
/* ------------------------------------------------------------------------ */

CStateMainMenu::~CStateMainMenu() { g_pGuiEngine->CloseDialog(DLG_MAIN); }

/* ------------------------------------------------------------------------ */
/* 0x4D5940 - Run                                                            */
/* ------------------------------------------------------------------------ */

bool CStateMainMenu::Run()
{
    if (m_param == 0) {
        if (!(g_menuRenderInit & 1)) {
            g_menuRenderInit |= 1;
            g_menuLastRender = timeGetTime();
        }
        if (g_menuLastRender + 30 < timeGetTime()) {
            g_menuLastRender = timeGetTime();
            g_pGuiEngine->RenderGui();
            g_pGfxEngine->RenderFrame(false, false);
            g_pGfxEngine->ShowFrame();
        }
    }
    return !m_leave;
}

/* ------------------------------------------------------------------------ */
/* 0x4D51A0 - menu commands                                                  */
/* ------------------------------------------------------------------------ */

static void ShowErrorDialog()
{
    g_pGuiEngine->CloseDialog(DLG_MAIN);
    g_pGuiEngine->OpenDialog(DLG_ERROR, MainScreenErrorDialogProc);
}

/* manual / tips: the original passes both strings by value, ShowHtml destroys them */
static bool ShowHtmlPage(MsvcString *(CC_CDECL *getPath)(MsvcString *))
{
    MsvcString anchor, path;
    anchor.Init("");
    getPath(&path);
    return FUN_004ed430_ShowHtml(path, anchor);
}

bool CStateMainMenu::HandleEvent(const CEvn_Event *ev)
{
    GameStateFactory next;
    switch (ev->type) {
    case CMD_KEY: {
        /* a hidden key combination (two presses with both modifier bits 0xC set, then a third) runs the
           installation check */
        bool modifiers = (ev->lParam & 0xC) == 0xC;
        if (m_keySequence < 2) {
            if (ev->wParam == 2 && modifiers)
                m_keySequence++;
            else
                m_keySequence = 0;
        }
        if (ev->wParam == 3 && m_keySequence == 2 && modifiers) {
            bool ok = ((bool (CC_THISCALL *)(void *, int))VFUNC(g_pDisplayInfo, 3))(g_pDisplayInfo, 0);
            MessageBoxA(g_hMainWnd, ok ? "Check successful." : "Check failed!", "Installation check",
                        ok ? MB_ICONINFORMATION : MB_ICONWARNING);
        }
        return true;
    }
    case CMD_SINGLE_PLAYER:
        CGameStateHandler::PushState(STATE_LOCAL_TYPE, 0);
        g_stateListChanged = 1;
        return true;
    case CMD_MULTIPLAYER:
        if (!g_hasWinsock2) {
            static const char kText[] = "Netzwerkfehler! Bitte \xfc" "berpr\xfc" "fen Sie die Netzwerkkonfiguration!";
            MSVCP60_Assign(g_networkErrorText, kText, sizeof kText - 1);
            ShowErrorDialog();
            return true;
        }
        next = STATE_MULTIPLAYER;
        break;
    case CMD_EXIT:
        CGameStateHandler::PushState(STATE_STARTUP, 1); /* the same state function, parameter 1 = leave the game */
        g_stateListChanged = 1;
        return false;
    case CMD_LOAD_GAME:      next = STATE_LOAD_GAME; break;
    case CMD_TUTORIAL:       next = STATE_TUTORIAL; break;
    case CMD_CREDITS:        next = STATE_CREDITS; break;
    case CMD_MANUAL:
        if (!ShowHtmlPage(FUN_004d56c0_GetManualPath))
            ShowErrorDialog();
        return true;
    case CMD_TIPS:
        ShowHtmlPage(FUN_004d5800_GetTipsPath);
        return true;
    case CMD_CLOSE_ERROR:
        g_pGuiEngine->CloseDialog(DLG_ERROR);
        S4R_OpenStartScreens();
        return true;
    case CMD_MISSIONCD:      next = STATE_MENU_MISSIONCD; break;
    case CMD_ADDON:          next = STATE_MENU_ADDON; break;
    case CMD_MISSIONCD2:     next = STATE_MENU_MISSIONCD2; break;
    case CMD_MISSIONCD3: {
        /* the only case of this function where the compiler inlined std::list::insert(end(), state) */
        CGameStateHandler::PushStateInlined(STATE_MENU_MISSIONCD3, 1);
        g_stateListChanged = 1;
        S4R_Log("main menu command 0x%X", ev->type);
        return true;
    }
    default:
        return false;
    }
    S4R_Log("main menu command 0x%X", ev->type);
    CGameStateHandler::PushState(next, 1);
    g_stateListChanged = 1;
    return true;
}

/* Entry points for the hooks on the original members (qualified calls, no virtual dispatch) */
CStateMainMenu *CC_THISCALL S4R_MainMenuState_ctor(CStateMainMenu *self, int param) { return new (self) CStateMainMenu(param); }
void CC_THISCALL S4R_MainMenuState_dtor(CStateMainMenu *self) { self->CStateMainMenu::~CStateMainMenu(); }
CStateMainMenu *CC_THISCALL S4R_MainMenuState_DeletingDtor(CStateMainMenu *self, int flags)
{
    self->CStateMainMenu::~CStateMainMenu();
    if (flags & 1)
        operator delete(self);
    return self;
}
bool CC_THISCALL S4R_MainMenuState_Run(CStateMainMenu *self) { return self->CStateMainMenu::Run(); }
bool CC_THISCALL S4R_MainMenuState_HandleEvent(CStateMainMenu *self, const CEvn_Event *ev)
{
    return self->CStateMainMenu::HandleEvent(ev);
}

/* ------------------------------------------------------------------------ */
/* 0x540420 - dialog procedure of the main screen                            */
/* ------------------------------------------------------------------------ */

/* button position (row of g_mainMenu) of the controls 0x9E3..0x9F7 */
static const signed char kControlPosition[0x15] = {2, 3, 8, 4, 0, 5, 6, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                                                   1, 9, 10, 11};

bool CC_CDECL S4R_MainScreenDialogProc(int event, int ctrl, int param)
{
    if (!g_pEventEngine)
        return false;

    switch (event) {
    case GUI_EVENT_OPEN:
        S4R_BuildMainScreen();
        break;
    case GUI_EVENT_HOVER:
        FUN_005723d0_GuiSound(((unsigned)ctrl >> 16) & 1 ? 1 : 0);
        break;
    case GUI_EVENT_CLICK: {
        FUN_005723d0_GuiSound(2);
        unsigned i = (unsigned)(ctrl & 0xFFFF) - 0x9E3;
        if (i >= sizeof kControlPosition || kControlPosition[i] < 0)
            break;
        /* send the command of the button to the current state (0x4D51A0 for the main menu) */
        S4R_SendCommand(g_mainMenu[kControlPosition[i]][g_mainMenuCombo].command);
        break;
    }
    case GUI_EVENT_TOOLTIP:
        g_pGuiEngine->SetTooltip(param == -1 ? "" : g_pTextManager->GetText(param));
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* 0x53D8F0 - game setup dialog                                              */
/* ------------------------------------------------------------------------ */

static void SetDialogText(int ctrl, int textId)
{
    const char *text = g_pTextManager->GetText(textId);
    g_pGuiEngine->SetText(g_currentDialog, ctrl, text);
}

static void UpdateAddOnFlag(IExtraCD *cd)
{
    if (cd->IsAvailable())
        g_setupFlags |= 1;
    else
        g_setupFlags &= ~1;
}

void CC_CDECL S4R_InitGameSetupDialog()
{
    if (!g_pTextManager)
        return;

    /* bit 0: the races of the Add-On or of Mission CD 2/3 can be used */
    if (g_pAddOn)
        UpdateAddOnFlag(g_pAddOn);
    if (!(g_setupFlags & 1)) {
        if (g_pMissionCD2)
            UpdateAddOnFlag(g_pMissionCD2);
        if (!(g_setupFlags & 1) && g_pMissionCD3 && g_pMissionCD3->IsAvailable())
            g_setupFlags |= 1;
    }

    SetDialogText(0x970, 0x7E1);
    SetDialogText(0x98C, 0x80E);
    SetDialogText(0x990, 0x819);
    SetDialogText(0x9AA, 0x7F1);
    SetDialogText(0x9B2, 0x805);
    SetDialogText(0x9B1, 0x802);
    SetDialogText(0x9B3, 0x807);
    SetDialogText(0x9BD, 0x80C);
    g_pGuiEngine->SetEditProperties(g_currentDialog, 0x9BE, 8, 0x7F);
    g_pGuiEngine->SetEditProperties(g_currentDialog, 0x994, 0x20, 4);
    SetDialogText(0x9CA, 0x804);
    SetDialogText(0x9CD, 0x129);

    bool newRaces = g_pAddOn->IsAvailable() || g_pMissionCD2->IsAvailable();
    g_pGuiEngine->SetControlVisibility(g_currentDialog, 0x9CD, newRaces);
    newRaces = g_pAddOn->IsAvailable() || g_pMissionCD2->IsAvailable();
    g_pGuiEngine->SetControlVisibility(g_currentDialog, 0x9CC, newRaces);
    g_pGuiEngine->SelectControl(g_currentDialog, 0x9CC, g_setupFlags & 1);

    bool anyAddOn = g_pMissionCD->IsAvailable() || g_pAddOn->IsAvailable() ||
                    g_pMissionCD2->IsAvailable() || g_pMissionCD3->IsAvailable();
    g_pGuiEngine->EnableControl(g_currentDialog, 0x9CB, anyAddOn);
    g_pGuiEngine->EnableControl(g_currentDialog, 0x991, g_currentDialog == DLG_SETUP_SINGLE);
    S4R_Log("game setup dialog 0x%X: new races checkbox %s, %s, add-on settings %s", g_currentDialog,
            newRaces ? "shown" : "hidden", (g_setupFlags & 1) ? "checked" : "unchecked", anyAddOn ? "enabled" : "disabled");
}

/* ------------------------------------------------------------------------ */
/* 0x532E70 - session list of the multiplayer lobby                          */
/* ------------------------------------------------------------------------ */

/* session object of the lobby */
#define SESSION(i)              (g_lobbySessions[i])
#define SESSION_NAME(s)         (*(const wchar_t **)((s) + 0x04)) /* std::wstring buffer */
#define SESSION_MAP(s)          (*(const char **)((s) + 0x14))    /* std::string buffer */
#define SESSION_PLAYERS(s)      (*(int *)((s) + 0x30))
#define SESSION_MAX_PLAYERS(s)  (*(int *)((s) + 0x34))
#define SESSION_TYPE(s)         (*(int *)((s) + 0x38))
#define SESSION_LOCKED(s)       (*(uint8_t *)((s) + 0x3C))
#define SESSION_NEEDS_ADDON(s)  (*(uint8_t *)((s) + 0x45))

void CC_CDECL S4R_UpdateLobbyList()
{
    /* The original builds an empty std::string through two temporaries and erases it at the end;
       the inlined string code has no visible effect. */
    MsvcString unused;
    unused.Init("");

    char buf[256];
    for (int i = 0; i < 8; i++) {
        const int *row = g_lobbyRows[i];
        int        idx = g_lobbyScroll + i;
        if (i < g_lobbySessionCount && g_lobbySessions) {
            const wchar_t *name = SESSION_NAME(SESSION(idx));
            crt_wcstombs(buf, name ? name : MsvcWString_Nullstr, sizeof buf);
            g_pGuiEngine->SetText(DLG_LOBBY, row[0], buf);
            g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[0], true);
            g_pGuiEngine->EnableControl(DLG_LOBBY, row[0],
                                     SESSION_PLAYERS(SESSION(idx)) < SESSION_MAX_PLAYERS(SESSION(idx)));
            if (!g_pAddOn->IsAvailable() && !g_pMissionCD2->IsAvailable())
                g_pGuiEngine->EnableControl(DLG_LOBBY, row[0], !(SESSION_NEEDS_ADDON(SESSION(idx)) & 1));

            const char *map = SESSION_MAP(SESSION(idx));
            g_pGuiEngine->SetText(DLG_LOBBY, row[1], map ? map : MsvcString_Nullstr);
            g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[1], true);

            wsprintfA(buf, " %d - %d", SESSION_PLAYERS(SESSION(idx)), SESSION_MAX_PLAYERS(SESSION(idx)));
            g_pGuiEngine->SetText(DLG_LOBBY, row[2], buf);
            g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[2], true);

            int type  = SESSION_TYPE(SESSION(idx));
            int image = type == 1 ? 0x1F : type == 2 ? 0x1E : 0x1D;
            g_pGuiEngine->SetImages(DLG_LOBBY, row[3], image, 0);
            g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[3], true);

            g_pGuiEngine->SetImages(DLG_LOBBY, row[4], SESSION_LOCKED(SESSION(idx)) ? 0x59 : 0x57, 0);
            g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[4], true);
        } else {
            for (int c = 0; c < 5; c++)
                g_pGuiEngine->SetControlVisibility(DLG_LOBBY, row[c], false);
        }
    }

    unused.Free();
}
