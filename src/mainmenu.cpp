/*
 * mainmenu.cpp - building the main screen of the main menu
 *
 * The main screen is dialog 0 of "Menu\GUISetStartscreens.dat". Its dialog
 * procedure (0x540420) calls S4R_BuildMainScreen when the dialog opens.
 *
 * The screen has 12 button positions. Which button sits at which position
 * depends on the installed add-ons, so the game keeps a table
 * g_mainMenu[position][combination] of {command, text id, visible}, where the
 * combination is a bit mask of the installed add-ons:
 *     1 = Mission CD, 2 = Add-On, 4 = Mission CD 2, 8 = Mission CD 3.
 * Clicking a button sends the command of the entry to the main menu state
 * (0x4D51A0); the add-on commands open the add-ons' own menus:
 *     0x1B59 Mission CD    0x1F41 Add-On    0x2329 Mission CD 2    0x251D Mission CD 3
 *
 * So whether the "New World" entry (Mission CD 2) appears is decided by
 * g_pMissionCD2->IsAvailable(), see addons.c.
 */
#include "s4.h"

#define CMD_MISSIONCD3  0x251D
#define TEXT_MISSIONCD3 0xEAA
#define CMD_SINGLEPLAYER_ROW_MARK 0x2B /* the Mission CD 3 button is inserted above the entry with this command */

#define GUI_DIALOG_MAIN 0
#define CTRL_VERSION    0x9EB
#define CTRL_COPYRIGHT  0x9F3
#define CTRL_LOGO       0x9EC

typedef struct MenuInit { int command, textId; uint8_t visible; } MenuInit;

/* g_mainMenu[0..10][0..7] as the original stores them (extracted from the code at 0x53f1eb..0x53f9dd) */
static const MenuInit kInitialMenu[11][8] = {
    {{0x2f, 0x835, 0}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}, {0x2f, 0x835, 1}},
    {{0x2f, 0x835, 1}, {0x1b59, 0xba0, 1}, {0x1f41, 0x2f, 1}, {0x1f41, 0x2f, 1}, {0x2329, 0xa15, 1}, {0x1b59, 0xba0, 1}, {0x1f41, 0x2f, 1}, {0x1f41, 0x2f, 1}},
    {{0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x1b59, 0xba0, 1}, {0x2b, 0x817, 1}, {0x2329, 0xa15, 1}, {0x2329, 0xa15, 1}, {0x1b59, 0xba0, 1}},
    {{0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}, {0x2b, 0x817, 1}, {0x2329, 0xa15, 1}},
    {{0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}, {0x2c, 0x809, 1}, {0x2b, 0x817, 1}},
    {{0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}, {0x32, 0x7f0, 1}, {0x2c, 0x809, 1}},
    {{0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}, {0x33, 0x81c, 1}, {0x32, 0x7f0, 1}},
    {{0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}, {0x2e, 0x7ee, 1}, {0x33, 0x81c, 1}},
    {{0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}, {0x31, 0x7d0, 1}, {0x2e, 0x7ee, 1}},
    {{0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 1}, {0x2d, 0x7e0, 1}, {0x31, 0x7d0, 1}},
    {{0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2d, 0x7e0, 0}, {0x2329, 0x2f, 0}, {0x2d, 0x7e0, 0}, {0x2329, 0x2f, 0}, {0x2329, 0xa15, 0}, {0x2d, 0x7e0, 1}},
};

/* control of each button position */
static const int kPositionControl[12] = {0x9E7, 0x9F4, 0x9E3, 0x9E4, 0x9E6, 0x9E8, 0x9E9, 0x9EA, 0x9E5, 0x9F5, 0x9F6, 0x9F7};

/* order in which the original sets the texts and the visibility (it matters only for identical behaviour) */
static const int kTextOrder[12]       = {2, 3, 8, 4, 0, 5, 6, 7, 1, 9, 10, 11};
static const int kVisibilityOrder[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

static void SetEntry(MenuEntry *e, int command, int textId, uint8_t visible)
{
    e->command = command;
    e->textId  = textId;
    e->visible = visible;
}

static void CopyEntry(MenuEntry *dst, const MenuEntry *src)
{
    /* the original copies the three dwords, padding included */
    memcpy(dst, src, sizeof *dst);
}

static void FillMenuTable(void)
{
    for (int pos = 0; pos < 11; pos++)
        for (int combo = 0; combo < 8; combo++) {
            const MenuInit *m = &kInitialMenu[pos][combo];
            SetEntry(&g_mainMenu[pos][combo], m->command, m->textId, m->visible);
        }
    for (int combo = 0; combo < 16; combo++)
        SetEntry(&g_mainMenu[11][combo], 0x2D, 0x7E0, 0);

    /*
     * With Mission CD 3 (combinations 8..15): take the layout without it (combo - 8)
     * and insert the Mission CD 3 button at the position of the 0x2B entry,
     * moving that entry and everything below it down by one.
     */
    for (int combo = 8; combo < 16; combo++) {
        int pos = 11;
        do {
            pos--;
            CopyEntry(&g_mainMenu[pos + 1][combo], &g_mainMenu[pos][combo - 8]);
        } while (g_mainMenu[pos][combo - 8].command != CMD_SINGLEPLAYER_ROW_MARK);
        SetEntry(&g_mainMenu[pos][combo], CMD_MISSIONCD3, TEXT_MISSIONCD3, 1);
        while (pos > 0) {
            pos--;
            CopyEntry(&g_mainMenu[pos][combo], &g_mainMenu[pos][combo - 8]);
        }
    }
}

/* bit mask of the installed add-ons, computed with the same calls in the same order as the original */
static int InstalledAddOnCombination(void)
{
    int combo;
    if (g_pMissionCD->IsAvailable() && g_pAddOn->IsAvailable() && g_pMissionCD2->IsAvailable())
        combo = 7;
    else if (g_pMissionCD2->IsAvailable())
        combo = g_pMissionCD->IsAvailable() ? 5 : (g_pAddOn->IsAvailable() ? 6 : 4);
    else if (g_pAddOn->IsAvailable())
        combo = g_pMissionCD->IsAvailable() ? 3 : 2;
    else
        combo = g_pMissionCD->IsAvailable() ? 1 : 0;
    if (g_pMissionCD3->IsAvailable())
        combo += 8;
    return combo;
}

/* 0x53f1d0 - fill the main screen: button table, add-on combination, texts, visibility, version, logo */
void CC_CDECL S4R_BuildMainScreen()
{
    FillMenuTable();
    g_mainMenuCombo = InstalledAddOnCombination();
    if (!g_pTextManager)
        return;

    for (int i = 0; i < 12; i++) {
        int pos = kTextOrder[i];
        const char *text = g_pTextManager->GetText(g_mainMenu[pos][g_mainMenuCombo].textId);
        g_pGuiEngine->SetText(GUI_DIALOG_MAIN, kPositionControl[pos], text);
    }
    for (int i = 0; i < 12; i++) {
        int pos = kVisibilityOrder[i];
        g_pGuiEngine->SetControlVisibility(GUI_DIALOG_MAIN, kPositionControl[pos],
                                        g_mainMenu[pos][g_mainMenuCombo].visible);
    }

    /* not in the original: show the decision in the log */
    S4R_Log("main screen: add-on combination %d (MissionCD %d, AddOn %d, MissionCD2 %d, MissionCD3 %d)",
            g_mainMenuCombo, g_mainMenuCombo & 1, (g_mainMenuCombo >> 1) & 1, (g_mainMenuCombo >> 2) & 1,
            (g_mainMenuCombo >> 3) & 1);
    for (int pos = 0; pos < 12; pos++) {
        const MenuEntry *e = &g_mainMenu[pos][g_mainMenuCombo];
        const char *text = g_pTextManager->GetText(e->textId);
        S4R_Log("  button %2d: command 0x%04X  text 0x%03X  %-7s \"%s\"", pos, e->command, e->textId,
                e->visible ? "shown" : "hidden", text ? text : "");
    }
    const char *md2 = g_pTextManager->GetText(0xA15);
    const char *md3 = g_pTextManager->GetText(TEXT_MISSIONCD3);
    S4R_Log("  (button texts of the other add-ons: MissionCD2 0xA15 \"%s\", MissionCD3 0xEAA \"%s\")", md2 ? md2 : "",
            md3 ? md3 : "");

    char version[64];
    wsprintfA(version, " V%d.%02d.%d", g_versionMajor, g_versionMinor, g_versionBuild);
    g_pGuiEngine->SetText(GUI_DIALOG_MAIN, CTRL_VERSION, version);

    /* "(c) " + copyright text; the original builds it in a std::string */
    char copyright[1024] = "\xA9 ";
    const char *owner = g_pTextManager->GetText(0x466);
    if (owner)
        lstrcpynA(copyright + 2, owner, sizeof copyright - 2);
    g_pGuiEngine->SetText(GUI_DIALOG_MAIN, CTRL_COPYRIGHT, copyright);

    /* German logo for language 1, international logo otherwise */
    g_pGuiEngine->SetImages(GUI_DIALOG_MAIN, CTRL_LOGO, g_cfgLanguage == 1 ? 0x82 : 0x83, 0);
}

/*
 * 0x4d6050 - create the GUI engine with the start screens' GUI set; dialog 0 (main screen) opens.
 * CStateBriefing (0x4c22d0) and CStateEndStatistic (0x4c4680) have copies of this function that
 * differ only in the dialog and its procedure; all three use S4R_CreateGuiEngineWith.
 */
bool S4R_CreateGuiEngineWith(void *guiSet, int dialog, GuiDialogProc proc)
{
    if (g_pGuiEngine)
        return false;
    if (GetGuiInterfaceVersion() != 0x78) {
        MessageBoxA(g_hMainWnd, "Wrong version of GUI engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of GUI engine!");
        return false;
    }

    void *mem = game_new(1); /* IGuiEngine has no data members */
    IGuiEngine *gui = mem ? IGuiEngine_ctor(mem) : NULL;
    g_pGuiEngine = gui;
    gui->Init(g_pGfxEngine, g_pGfxManager, guiSet, dialog, proc, g_cfgLanguage);

    POINT origin = {0, 0};
    RECT  rc;
    ClientToScreen(g_hMainWnd, &origin);
    if (g_cfgFullscreen)
        GetWindowRect(g_hMainWnd, &rc);
    else
        GetClientRect(g_hMainWnd, &rc);
    g_pGuiEngine->Resize(origin.x, origin.y, rc.right, rc.bottom);
    return true;
}

bool CC_CDECL S4R_CreateGuiEngine(void *guiSet)
{
    return S4R_CreateGuiEngineWith(guiSet, GUI_DIALOG_MAIN, S4R_MainScreenDialogProc);
}
