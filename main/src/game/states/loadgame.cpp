/*
 * loadgame.cpp - "Load Game" from the main menu: the kind of save (CStateLoadType, dialog 5), the list
 * of the saves of that kind (CStateLoadGame, dialog 6), and the save list itself, which the in-game
 * save dialog uses as well (gameinput.cpp rebuilds it after saving).
 *
 *   CStateLoadType      0x4CB930  the kind of save game (dialog 5)
 *   CStateLoadGame      0x4CAB50  the list of saves (dialog 6); OK loads the chosen one (0x4D5C50, original)
 *   0x4CB080            the save list: Save\*.exe whose header matches the kind, in the table at 0x7B6618
 *   0x4CB520, 0x4CB560  freeing the list and one entry
 *   0x4CB600            reading a save's header (in try { } catch (...) { })
 *   0x53C680, 0x53C070  the dialog procedures, with 0x53C650, 0x53C040 (titles) and 0x53BD70 (list rows)
 *
 *   0x4D5C50            the loader: the header of the chosen save into new game settings, the network
 *                       object, and the next state (CStateGame, or the network lobby)
 */
#include "s4.h"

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

#define game_operator_plus_sc     ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const char *))0x005B0118) /* string + "text" */
#define g_briefingSubtitle        (*(MsvcString *)0x007B43FC) /* control 0x815 of the briefing, singleplayer.cpp */

/* MSVCRT, through the game's IAT */
struct MsvcFindData { unsigned attrib; int32_t timeCreate, timeAccess, timeWrite; uint32_t size; char name[260]; };
#define crt_findfirst   ((intptr_t (CC_CDECL *)(const char *, MsvcFindData *))IAT_PTR(0x005C1724))
#define crt_findnext    ((int (CC_CDECL *)(intptr_t, MsvcFindData *))IAT_PTR(0x005C171C))
#define crt_mbsstr      ((unsigned char *(CC_CDECL *)(const unsigned char *, const unsigned char *))IAT_PTR(0x005C1734))
#define MSVCP60_AppendN ((MsvcString * (CC_THISCALL *)(MsvcString *, const char *, unsigned))IAT_PTR(0x005C13BC))

static void Append(MsvcString &s, const char *text) { MSVCP60_AppendN(&s, text, (unsigned)strlen(text)); }

/* delete g_gameSettings (inlined: ~CGameSettings + operator delete) */
static void DeleteGameSettings()
{
    char *gs = g_gameSettings;
    if (gs) {
        ((CGameSettings *)gs)->~CGameSettings();
        game_delete(gs);
        g_gameSettings = NULL;
    }
}

static void SetGuiModeIfNeeded()
{
    if (!g_pGfxEngine || !g_pGfxEngine->IsGuiMode())
        S4R_SetGuiGfxMode(-1);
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

static void SetTooltip(int param) { g_pGuiEngine->SetTooltip(param == -1 ? g_emptyText : g_pTextManager->GetText(param)); }
static void SetTooltipExt(int param) { g_pGuiEngine->SetTooltipExt(param == -1 ? g_emptyText : g_pTextManager->GetText(param)); }

/* ------------------------------------------------------------------------ */
/* the save list                                                             */
/* ------------------------------------------------------------------------ */

/* the header of a map or save game (chunk 0x82), read by S4R_MapAddOnsAvailable; 0x858 bytes */
struct SaveHeader {
    const void *vtable;   /* 0x5D91B0: vfunc 0 reads it from the archive */
    uint32_t    flags;    /* +4: version and the add-ons needed (addons.cpp) */
    int         campaign; /* +8: 0 = no campaign; 5..10 need the Mission CD */
    int         unk0C;
    int         kind;     /* +0x10: the game kind (CGameSettings +0x290) */
    uint8_t     unk14[0x164 - 0x14];
    char        text[0x42C - 0x164]; /* +0x164: the text shown in the list */
    char        subtitle[0x858 - 0x42C]; /* +0x42C: the text the loader keeps for the screen */
};
#define VTBL_SaveHeader ((const void *)0x005D91B0)
#define VTBL_CUserLogoChunk ((const void *)0x005D9914)

/* the chunk file of the save (BaseLib, as in savegame.cpp) */
struct SaveHeaderLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    MsvcString         path;
    volatile bool      pathAlive;
    SaveHeader         header;
};

/* the body of the try block of 0x4cb600 */
static __attribute__((noinline)) bool ReadSaveHeaderTry(SaveHeaderLocals *l, const char *path, int saveType,
                                                        MsvcString *text)
{
    l->path.Init(path);
    l->pathAlive = true;
    S4R_CMapFile_Open(CHUNKFILE(l->file), &l->path, 1, 0);
    l->pathAlive = false;
    l->path.Free();
    l->header.vtable = VTBL_SaveHeader;
    if (!S4R_MapAddOnsAvailable(l->file, &l->header)) {
        S4R_CMapFile_Close(CHUNKFILE(l->file));
        return false;
    }
    S4R_CMapFile_Close(CHUNKFILE(l->file));
    text->Assign(l->header.text);

    const SaveHeader &h = l->header;
    switch (saveType) {
    case 1:
    case 2:
    case 4:
        return h.kind == saveType && h.campaign == 0;
    case 3:
        if (h.campaign < 5 || h.campaign > 10)
            return h.kind == saveType;
        return h.kind == saveType && g_pMissionCD->IsAvailable();
    default:
        return false;
    }
}

/* 0x4cb600 - read the header of a save: its text, and whether it is of the kind asked for. Any
   exception (a file that cannot be opened or read) makes the result false. */
bool CC_CDECL S4R_ReadSaveHeader(const char *path, int saveType, int, MsvcString *text)
{
    if (!path)
        return false;
    SaveHeaderLocals l;
    S4R_CMapFile_ctor(CHUNKFILE(l.file), 0);
    bool                   ok;
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        ok = ReadSaveHeaderTry(&l, path, saveType, text);
        CatchAll_End(frame);
    } else {
        /* catch (...): the original destroys the path while unwinding, then closes the file */
        if (l.pathAlive)
            l.path.Free();
        S4R_CMapFile_Close(CHUNKFILE(l.file));
        ok = false;
    }
    S4R_CMapFile_dtor(CHUNKFILE(l.file));
    return ok;
}

/* 0x4cb560 - ~SaveEntry */
void CC_THISCALL S4R_SaveEntry_dtor(SaveEntry *self)
{
    self->text.Free();
    self->name.Free();
    self->file.Free();
}

/* 0x4cb520 - free the entries of the list (the count is left as it is) */
void CC_CDECL S4R_FreeSaveList()
{
    for (int i = 0; i < g_saveCount; i++) {
        SaveEntry *e = g_saveTable[i];
        if (e) {
            S4R_SaveEntry_dtor(e);
            game_delete(e);
            g_saveTable[i] = NULL;
        }
    }
}

/* 0x4cb080 - build the list of the saves Save\*.exe of the game kind `saveType`. The chosen name
   starts empty, or as the map of a running network game. */
void CC_CDECL S4R_BuildSaveList(int saveType, int subType, int)
{
    S4R_FreeSaveList();
    g_saveName.Assign(g_emptyText);
    if (g_gameSettings) {
        g_saveIsNetGame = GS_INT(0x290) == 2;
        if (GS_INT(0x290) == 2) {
            MsvcString map;
            map.InitEmpty();
            map.Assign(*(const MsvcString *)(g_gameSettings + 0x10));
            g_saveName.Assign(map);
            map.Free();
        }
    }

    int        count = 0;
    MsvcString pattern;
    pattern.Init("Save");
    Append(pattern, "\\*");
    Append(pattern, ".exe");
    MsvcFindData fd;
    intptr_t     search = crt_findfirst(pattern.CStr(), &fd);
    if (search != -1) {
        SaveEntry **slot = g_saveTable;
        do {
            MsvcString path;
            path.Init("Save");
            Append(path, "\\");
            Append(path, fd.name);
            MsvcString text;
            text.InitEmpty();
            if (S4R_ReadSaveHeader(path.CStr(), saveType, subType, &text)) {
                SaveEntry *e = (SaveEntry *)game_new(sizeof(SaveEntry));
                if (e) {
                    e->file.InitEmpty();
                    e->name.InitEmpty();
                    e->text.InitEmpty();
                }
                /* bug of the original kept: no test against the 1000 entries of the table, and a
                   failed new is used as it is */
                *slot = e;
                e->file.Assign(fd.name);
                char name[260];
                strcpy(name, fd.name);
                if (unsigned char *ext = crt_mbsstr((unsigned char *)name, (const unsigned char *)".exe"))
                    *ext = 0;
                e->name.Assign(name);
                e->text.Assign(text);
                slot++;
                count++;
            }
            text.Free();
            path.Free();
        } while (crt_findnext(search, &fd) != -1);
        /* bug of the original kept: the search handle is never closed (_findclose) */
    }
    g_saveCount = count;
    g_saveList  = g_saveTable;
    pattern.Free();
}

/* ------------------------------------------------------------------------ */
/* CStateLoadType - the kind of save (dialog 5)                              */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateLoadType::Create(int param) { return new CStateLoadType(param); }

CStateLoadType::CStateLoadType(int)
{
    SetGuiModeIfNeeded();
    Open();
    S4R_Log("load type state created");
}

CStateLoadType::~CStateLoadType() { g_pGuiEngine->CloseDialog(DLG_LOAD_TYPE); }

void CStateLoadType::Open() { g_pGuiEngine->OpenDialog(DLG_LOAD_TYPE, S4R_LoadTypeDialogProc); }

bool CStateLoadType::Run()
{
    RenderMenu(g_loadTypeRenderInit, g_loadTypeLastRender);
    return true;
}

bool CStateLoadType::HandleEvent(const CEvn_Event *ev)
{
    switch (ev->type) {
    case EV_KEY_B:
        if ((ev->wParam & 0xFFFF) != VK_ESC)
            return false;
        S4R_SendCommand(CMD_LT_BACK);
        return true;
    case CMD_LT_KIND0: CGameStateHandler::PushState(STATE_LOAD_GAME, 0); break;
    case CMD_LT_SINGLE: CGameStateHandler::PushState(STATE_LOAD_GAME, 1); break;
    case CMD_LT_KIND1: CGameStateHandler::PushStateInlined(STATE_LOAD_GAME, 2); break;
    case CMD_LT_KIND2: CGameStateHandler::PushStateInlined(STATE_LOAD_GAME, 3); break;
    case CMD_LT_BACK: CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0); break;
    default:
        return false;
    }
    g_stateListChanged = 1;
    return true;
}

/* 0x53c650 */
void CC_CDECL S4R_InitLoadTypeDialog()
{
    if (g_pTextManager)
        g_pGuiEngine->SetText(DLG_LOAD_TYPE, 0x954, g_pTextManager->GetText(TEXT_LOAD_TITLE));
}

/* 0x53c680 */
bool CC_CDECL S4R_LoadTypeDialogProc(int event, int ctrl, int param)
{
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN:        S4R_InitLoadTypeDialog(); break;
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_CLICK:
        switch (ctrl & 0xFFFF) {
        case 0x955: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_BACK); break;
        case 0x956: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_KIND1); break;
        case 0x957: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_KIND2); break;
        case 0x95F: S4R_GuiSound(2); S4R_SendCommand(CMD_LT_SINGLE); break;
        }
        break;
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* CStateLoadGame - the list of saves (dialog 6)                             */
/* ------------------------------------------------------------------------ */

CGameState *CC_CDECL CStateLoadGame::Create(int param) { return new CStateLoadGame(param); }

CStateLoadGame::CStateLoadGame(int param)
{
    SetGuiModeIfNeeded();
    g_pGfxEngine->SetCursorShape(true, 4);
    /* bug of the original kept: the table is cleared before S4R_BuildSaveList frees it, so the
       entries of the previous list are never freed */
    memset(g_saveTable, 0, 1000 * sizeof(SaveEntry *));
    switch ((uint8_t)param) {
    case 0: saveType = 3; subType = 4; break;
    case 1: saveType = 3; subType = 1; break;
    case 2: saveType = 1; subType = 0; break;
    case 3: saveType = 2; subType = 0; break;
    /* other values leave both fields as new returned them, as in the original */
    }
    S4R_BuildSaveList(saveType, subType, 0);
    Open();
    g_pGfxEngine->SetCursorShape(true, 0);
    S4R_Log("load game state created, kind %d, %d saves", saveType, g_saveCount);
}

CStateLoadGame::~CStateLoadGame() { g_pGuiEngine->CloseDialog(DLG_LOAD_GAME); }

void CStateLoadGame::Open() { g_pGuiEngine->OpenDialog(DLG_LOAD_GAME, S4R_LoadGameDialogProc); }

bool CStateLoadGame::Run()
{
    RenderMenu(g_loadGameRenderInit, g_loadGameLastRender);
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
        g_stateListChanged = 1;
        return true;
    case CMD_LG_OK: {
        g_pGfxEngine->SetCursorShape(true, 4);
        S4R_Log("loading save '%s'", g_saveName.CStr());
        MsvcString name;
        name.InitEmpty();
        name.Assign(g_saveName);
        if (!S4R_LoadSave(name)) { /* destroys `name` */
            CGameStateHandler::PushStateInlined(STATE_MESSAGE, TEXT_LOAD_ERROR);
            CGameStateHandler::PushStateInlined(STATE_MAIN_MENU, 0);
            g_stateListChanged = 1;
        }
        return true;
    }
    default:
        return false;
    }
}

/* ------------------------------------------------------------------------ */
/* the loader 0x4d5c50                                                       */
/* ------------------------------------------------------------------------ */

/* what the catch bodies read of a CBBFileException (BB_Support.dll): +4 the cause, +8 the file name */
struct FileExceptionInfo {
    unsigned cause;
    char     file[0x110];
};

struct LoaderLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    SaveHeader         header;
    const void        *logo; /* a CUserLogoChunk: only its vtable */
};

/* ---------------------------------------------------------------------------
 * 0x4e69f0: the settings of a save or a map from the loader's header. Arguments: the path of the save, the
 * CGameSettings to fill, the SaveHeader. The header is read by its byte offsets: +0x4 flags (bits 20 and 21),
 * +0x8 campaign, +0xC mission, +0x10 game kind, +0x20 map size, +0x24 the wide name, +0x64 the map file name,
 * +0x180 the player count, +0x184 the team count, +0x188 the players (0x54 bytes each: +0x0 type, +0x4 the wide
 * name, +0x44 slot, +0x48 and +0x4C two ints, +0x50 team), +0x428, +0x82D..+0x84C.
 * The save's data chunk is read by CMapFile (player race table, 0x8C bytes at 0x7D19AC).
 * ------------------------------------------------------------------------- */
struct __attribute__((packed)) PackedInt { int v; };
struct __attribute__((packed)) PackedUnsigned { unsigned v; };
struct __attribute__((packed)) PackedU16 { uint16_t v; };
#define HDR_INT(s, off) (((const PackedInt *)((s) + (off)))->v)
#define HDR_UNS(s, off) (((const PackedUnsigned *)((s) + (off)))->v)
#define HDR_U16(s, off) (((const PackedU16 *)((s) + (off)))->v)
#define HDR_U8(s, off)  (*(const uint8_t *)((s) + (off)))

#define FUN_004f11c0_ResetPlayers ((void (CC_CDECL *)(void))0x004F11C0) /* original: resets the player globals */
#define FUN_004f13f0_Query        ((bool (CC_CDECL *)(void))0x004F13F0) /* original: its result is not used here */
#define FUN_004f1420_ResetFlags   ((void (CC_CDECL *)(void))0x004F1420) /* original: clears two flags */
#define G_SAVE_DATA               ((void *)0x007D19AC)                  /* the 0x8C bytes read from the save */
#define G_RACE_TABLE              ((const char *)0x007D19E4)            /* 0x30 bytes per player, the race at +0 */

/* 0x4c1eb0: copy n wide characters (no terminator) */
static void CopyWide(wchar_t *dst, const wchar_t *src, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
}

/* the try block of 0x4e69f0: open the save, read its player data chunk, close it (the trace lines of the original) */
static __attribute__((noinline)) void ReadSettingsTry(CMapFile *f, const MsvcString *path)
{
    S4R_CMapFile_Open(f, path, 1, 0);
    BBSupportTracePrintF(1, "\tOpen map file\t\tok");
    FUN_004f11c0_ResetPlayers();
    FUN_00404ea0_Archive_Read(f, 0x8C, 0, G_SAVE_DATA, 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_PLAYER_GAMEDATA\t\tok");
    FUN_004f13f0_Query();
    S4R_CMapFile_Close(f);
    BBSupportTracePrintF(1, "\tDone\t\tok");
}

void CC_CDECL S4R_ReadSaveSettings(MsvcString *path, CGameSettings *gs, void *hdr)
{
    const char *s = (const char *)hdr;

    gs->m_4bc = HDR_INT(s, 0x850);
    gs->m_4c0 = HDR_INT(s, 0x854);
    gs->m_29c.Assign(*path);

    /* the wide name of the save into m_name (kept when it cannot be grown) */
    unsigned nameLen = crt_wcslen((const wchar_t *)(s + 0x24));
    if (MSVCP60_WGrow(&gs->m_name, nameLen, true)) {
        CopyWide(gs->m_name.ptr, (const wchar_t *)(s + 0x24), nameLen);
        gs->m_name.len        = nameLen;
        gs->m_name.ptr[nameLen] = 0;
    }

    /* the players: type, address, team, slot, two ints and the name of each */
    unsigned players = HDR_UNS(s, 0x184);
    for (unsigned i = 0; i < players; i++) {
        const char *pl   = s + 0x188 + 0x54 * i;
        int         type = HDR_INT(pl, 0);
        gs->m_playerType[i] = type;
        gs->m_address[i]    = (type == 1) ? 0x0100007F : 0;
        gs->m_1a0[i]        = (type == 0);
        gs->m_0ec[i]        = HDR_INT(pl, 0x48);
        gs->m_110[i]        = HDR_INT(pl, 0x4C);
        gs->m_slot[i]       = HDR_INT(pl, 0x44);
        gs->m_team[i]       = HDR_U8(pl, 0x50);

        /* a temporary string from the wide name at +4 (empty when it cannot be grown), assigned to the player */
        MsvcWString tmp;
        tmp.InitEmpty();
        const wchar_t *pname = (const wchar_t *)(pl + 4);
        unsigned       len   = crt_wcslen(pname);
        if (MSVCP60_WGrow(&tmp, len, true)) {
            CopyWide(tmp.ptr, pname, len);
            tmp.len      = len;
            tmp.ptr[len] = 0;
        }
        gs->m_playerName[i].Assign(tmp);
        tmp.Free();
    }

    if (HDR_INT(s, 0x838) != -1) {
        gs->m_2bc = 1;
        gs->m_2c0 = HDR_INT(s, 0x838);
    }
    gs->m_30c = HDR_U8(s, 0x834);
    gs->m_2d4 = HDR_INT(s, 0x82D);
    gs->m_2d8 = HDR_U16(s, 0x831);
    gs->m_2da = HDR_U8(s, 0x833);

    gs->m_gameMode = HDR_INT(s, 0x10);
    gs->m_campaign = HDR_INT(s, 0x8);
    gs->m_mission  = HDR_INT(s, 0xC);

    /* the map file name: a temporary from the C string at +0x64 (empty when it cannot be grown) */
    MsvcString map;
    map.InitEmpty();
    const char *mapName = s + 0x64;
    unsigned    mapLen  = strlen(mapName);
    if (MSVCP60_Grow(&map, mapLen, true)) {
        for (unsigned i = 0; i < mapLen; i++)
            map.ptr[i] = mapName[i];
        map.len      = mapLen;
        map.ptr[mapLen] = 0;
    }
    gs->m_mapFile.Assign(map);
    map.Free();

    gs->m_2ac        = (HDR_INT(s, 0x10) != 2);
    gs->m_298        = HDR_INT(s, 0x848);
    gs->m_27c        = HDR_INT(s, 0x84C);
    gs->m_mapSize    = HDR_INT(s, 0x20);
    gs->m_4a0        = HDR_INT(s, 0x428);
    gs->m_arg2c      = 0x0100007F;
    gs->m_058        = HDR_INT(s, 0x184);
    gs->m_playerCount = HDR_INT(s, 0x180);
    gs->m_4b1        = (HDR_UNS(s, 4) >> 21) & 1;
    gs->m_4b0        = (HDR_UNS(s, 4) >> 20) & 1;

    /* the team count is the highest team number + 1; the default of m_30c is 5 or 1 */
    int maxTeam = 0;
    for (int i = 0; i < gs->m_058; i++)
        if (gs->m_team[i] > maxTeam)
            maxTeam = gs->m_team[i];
    gs->m_teamCount = maxTeam + 1;
    if (gs->m_30c == 0)
        gs->m_30c = (maxTeam == 0) ? 5 : 1;

    if (HDR_U8(s, 0x83C) == 0xFF)
        *(uint8_t *)(s + 0x83C) = 0; /* bug of the original kept: the header is written here */
    gs->m_4ac = HDR_U8(s, 0x844);
    if (gs->m_4a5 == 0xFF)
        gs->m_4a5 = HDR_U8(s, 0x83C);
    gs->m_4a6 = HDR_U8(s, 0x83D);
    gs->m_4a8 = HDR_INT(s, 0x840);

    /* the save's data chunk: catch (...) of the original; the file is destroyed in both cases */
    alignas(8) uint8_t       file[CHUNKFILE_SIZE];
    volatile bool            ok = true;
    volatile CatchAllFrame   frame;
    S4R_CMapFile_ctor(CHUNKFILE(file), 0);
    if (CATCH_ALL_TRY(frame)) {
        ReadSettingsTry(CHUNKFILE(file), path);
        CatchAll_End(frame);
    } else {
        ok = false;
    }
    S4R_CMapFile_dtor(CHUNKFILE(file));

    if (ok) {
        /* the race of each player from the save's data (only when the read worked) */
        for (int i = 0; i < gs->m_058; i++)
            gs->m_race[i] = *(const int *)(G_RACE_TABLE + 0x30 * i);
    }
    FUN_004f1420_ResetFlags();
}

/* the body of the try block: open the save and read its header and logo chunk (the logo is
   read and not used) */
static void ReadSaveFile(LoaderLocals *l, const MsvcString *path)
{
    S4R_CMapFile_Open(CHUNKFILE(l->file), path, 1, 1);
    S4R_MapAddOnsAvailable(l->file, &l->header); /* 0x4e65f0, the result is not used */
    FUN_00404ea0_Archive_Read(l->file, 0x88, 0, &l->logo, 0);
    S4R_CMapFile_Close(CHUNKFILE(l->file));
}

/* catch (CBBFileException&): 0 = no exception, 1 = caught (the exception goes to *info) */
static int __attribute__((noinline)) TryReadFile(LoaderLocals *l, const MsvcString *path, FileExceptionInfo *info)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        ReadSaveFile(l, path);
        CatchType_End(frame);
        return 0;
    }
    memcpy(&info->cause, (const void *)(frame.thrown + 4), sizeof info->cause);
    memcpy(info->file, (const void *)(frame.thrown + 8), sizeof info->file - 1);
    info->file[sizeof info->file - 1] = 0;
    return 1;
}

/* catch (CS4InvalidMapException&) around it: 2 = caught */
static int __attribute__((noinline)) TryReadInvalidMap(LoaderLocals *l, const MsvcString *path, FileExceptionInfo *info)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, ".?AVCS4InvalidMapException@@")) {
        int r = TryReadFile(l, path, info);
        CatchType_End(frame);
        return r;
    }
    return 2;
}

/* 0x4d5c50 - load the save `name` (without "Save\" and ".exe", destroyed here): read its header into
   new game settings and start the game (or the network lobby for a network game). false when the
   file cannot be read or is no valid map. */
bool CC_CDECL S4R_LoadSave(MsvcString name)
{
    LoaderLocals l;
    l.header.vtable = VTBL_SaveHeader;
    g_pGfxManager->DisableGfxFile(1);

    MsvcString tmp;
    game_operator_plus(&tmp, "Save\\", &name); /* name = "Save\\" + name + ".exe" */
    name.Assign(tmp);
    tmp.Free();
    game_operator_plus_sc(&tmp, &name, ".exe");
    name.Assign(tmp);
    tmp.Free();

    S4R_CMapFile_ctor(CHUNKFILE(l.file), 0);
    l.logo = VTBL_CUserLogoChunk;

    FileExceptionInfo exc;
    int               r = TryReadInvalidMap(&l, &name, &exc);
    if (r != 0) {
        S4R_Log("loading failed: %s", r == 1 ? "file exception" : "invalid map exception");
        if (r == 1)
            S4R_Trace("Preloadgame: File %s could not be opened. Cause %u", exc.file, exc.cause);
        else {
            /* bug of the original kept: the string object itself is the argument of %s */
            S4R_Trace("Preloadgame: File %s malformed!", name);
        }
        S4R_CMapFile_dtor(CHUNKFILE(l.file));
        name.Free();
        return false;
    }

    DeleteGameSettings();
    void *gs = game_new(0x4C4);
    if (gs)
        gs = new (gs) CGameSettings;
    g_gameSettings = (char *)gs;
    S4R_ReadSaveSettings(&name, (CGameSettings *)gs, &l.header);
    *(uint8_t *)(g_gameSettings + 0x294) = 1;

    g_briefingSubtitle.Assign(l.header.subtitle);

    if (g_pNetGame) {
        CppDeleteObject(g_pNetGame, 0);
        g_pNetGame = NULL;
    }
    void *net = game_new(0x18);
    if (net)
        net = FUN_0057c6b0_NetGame_ctor(net, GS_INT(0x290) == 2);
    g_pNetGame = net;

    if (GS_INT(0x290) == 2) {
        FUN_0057c730_NetGame_Start(net, 1, 0, 0, NULL);
        *(uint8_t *)(g_gameSettings + 0x4A6) = 1;
        CGameStateHandler::PushStateInlined(STATE_NETGAME_LOBBY, 1);
        g_stateListChanged = 1;
        FUN_0057d390(0x41B, 0);
    } else {
        FUN_0057c730_NetGame_Start(net, 1, 1, GS_INT(0x58), NULL);
        CGameStateHandler::PushStateInlined(STATE_GAME, 0);
        g_stateListChanged = 1;
    }
    S4R_CMapFile_dtor(CHUNKFILE(l.file));
    name.Free();
    return true;
}

/* 0x53c040 */
void CC_CDECL S4R_InitLoadGameDialog()
{
    if (g_pTextManager)
        g_pGuiEngine->SetText(DLG_LOAD_GAME, 0x922, g_pTextManager->GetText(TEXT_LOAD_TITLE));
}

/* 0x53bd70 - fill the 18 rows from the first shown entry; the chosen one is drawn with font 2 and
   its name becomes g_saveName */
void CC_CDECL S4R_UpdateSaveListRows()
{
    IGuiEngine *gui = g_pGuiEngine;
    for (int i = 0; i < LOAD_ROWS; i++) {
        const int *row = g_loadRows[i];
        int        idx = g_loadScroll + i;
        /* bug of the original kept: the row number is tested against the count, not the entry index;
           with a scroll position left from a longer list, rows past the end read empty table slots */
        if (i < g_saveCount && g_saveList) {
            int font;
            if (idx == g_loadSelected) {
                g_saveName.Assign(g_saveList[idx]->name);
                font = 2;
            } else {
                font = 1;
            }
            gui->SetText(DLG_LOAD_GAME, row[0], g_saveList[idx]->name.CStr());
            gui->SetText(DLG_LOAD_GAME, row[1], g_saveList[idx]->text.CStr());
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
    if (!g_pEventEngine)
        return false;
    switch (event) {
    case GUI_EVENT_OPEN: {
        bool more = false;
        S4R_InitLoadGameDialog();
        /* bug of the original kept: the scroll position is never reset */
        g_loadSelected = 0;
        if (g_saveCount <= 0) {
            g_pGuiEngine->EnableControl(DLG_LOAD_GAME, 0x926, false);
        } else {
            g_pGuiEngine->EnableControl(DLG_LOAD_GAME, 0x926, true);
            if (g_saveCount > LOAD_ROWS)
                more = true;
            S4R_UpdateSaveListRows();
        }
        g_pGuiEngine->EnableControl(DLG_LOAD_GAME, 0x924, more);
        g_pGuiEngine->EnableControl(DLG_LOAD_GAME, 0x925, more);
        break;
    }
    case GUI_EVENT_HOVER:       S4R_GuiSound(ctrl & 0x10000 ? 1 : 0); break;
    case GUI_EVENT_TOOLTIP:     SetTooltip(param); break;
    case GUI_EVENT_TOOLTIP_EXT: SetTooltipExt(param); break;
    case GUI_EVENT_WHEEL: {
        short delta = (short)((unsigned)ctrl >> 16);
        if (delta > 0) {
            if (g_loadScroll > 0) {
                g_loadScroll--;
                RefreshRows();
            }
        } else if (delta < 0) {
            if (g_loadScroll + LOAD_ROWS < g_saveCount) {
                g_loadScroll++;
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
            if (g_loadScroll > 0) {
                g_loadScroll--;
                RefreshRows();
            }
            break;
        case 0x925: /* down */
            if (g_loadScroll + LOAD_ROWS < g_saveCount) {
                g_loadScroll++;
                RefreshRows();
            }
            break;
        case 0x926: /* OK */
            S4R_GuiSound(2);
            S4R_SendCommand(CMD_LG_OK, (unsigned)g_loadSelected);
            break;
        default:
            /* a row: name controls 0x927 (row 0), 0x929..0x939 (rows 1..17), text controls 0x928, 0x93A..0x94A */
            if (id >= 0x927 && id <= 0x94A) {
                int row = id <= 0x928 ? 0 : id <= 0x939 ? id - 0x928 : id - 0x939;
                g_loadSelected = g_loadScroll + row;
                RefreshRows();
            }
            break;
        }
        break;
    }
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* the in-game save dialog: the row chosen in the save list                  */
/* ------------------------------------------------------------------------ */
#define g_saveDialogScroll GAME_VAR(int, 0x00A18258) /* the first row of the list; added to the row clicked. Written by 0x55E6A0
                                                         (reset to 0 when the dialog is shown) and by 0x55EB3C (one row up or
                                                         down, the wheel handlers 0x55E952 and 0x55E979) */
/* IGuiEngine methods of GuiEngine2.dll: __stdcall, this first */
#define GUI_SetText        ((bool (CC_STDCALL *)(IGuiEngine *, int, int, const char *))IAT_PTR(0x005C127C))
#define GUI_EnableControl  ((bool (CC_STDCALL *)(IGuiEngine *, int, int, bool))IAT_PTR(0x005C1298))

/* 0x55e480: the row of the save list at `row` (plus the scroll) was chosen in the in-game save dialog: its name
   goes to the label (control 0x392 of dialog 0x21), becomes the chosen name g_saveName, and the OK control (0x390)
   is enabled. Nothing happens in a network game or for a row beyond the list. */
void CC_CDECL S4R_SelectSaveRow(int row)
{
    if (g_saveIsNetGame)
        return;
    int i = g_saveDialogScroll + row;
    if (i >= g_saveCount)
        return;
    const char *text = g_saveList[i]->name.ptr;
    if (!text)
        text = MsvcString_Nullstr;
    GUI_SetText(g_pGuiEngine, 0x21, 0x392, text);
    /* the original's inline std::string assign: the same value (the buffer may differ) */
    g_saveName.Assign(text);
    GUI_EnableControl(g_pGuiEngine, 0x21, 0x390, true);
}

/* ------------------------------------------------------------------------ */
/* hook entry points                                                         */
/* ------------------------------------------------------------------------ */
S4R_STATE_THUNKS(CStateLoadType)
S4R_STATE_THUNKS(CStateLoadGame)
