/*
 * render.cpp - the render part of S4_Main: creating and configuring GfxEngine.dll's IGfxEngine, the
 * GUI graphics manager, switching between the 800x600 menus and the game, drawing a frame of the game
 * and the callbacks through which GfxEngine reads the map
 *
 *   0x4EC130  create the IGfxEngine (interface version 0xE5) and initialise it    -> g_pGfxEngine
 *   0x4EC270  fill the render configuration (0x7B9398) from the settings and the window, then
 *             InitEngine or RebuildRenderEnvironment; on failure fall back to the defaults
 *             (software, 800x600) and as a last resort show a message and exit
 *   0x4ED2B0  window styles and size for fullscreen / the windowed menus / the windowed game
 *   0x4EC900  create the CGfxManager (GUI graphics sets)                          -> g_pGfxManager
 *   0x4ECBC0  can GfxEngine run a resolution?  0x4ECC90  switch to the menus or the game (resolution,
 *             window, the GUI sets of the local player's race)
 *   0x4C6110  CStateGame::DrawGame: render the frame and time it
 *   0x4C64B0  CStateGame::SetupMapLayers: the map arrays and the callbacks below
 *   0x476D00 object layer (the object's own vfunc 5), 0x402DD0 minimap colour of a cell,
 *   0x402F20 / 0x402F30 icon layer, 0x402F90 owner id of a cell
 *
 * GfxEngine.dll (the renderer itself) and the CGfxManager class (0x583xxx-0x58Axxx, its reload callback
 * 0x587BE0 included) stay original; so do the per-object vfunc 5 that build an SGfxObjectInfo.
 */
#include "s4.h"

#define g_renderCfg      GAME_VAR(SGfxRenderConfiguration, 0x007B9398)
struct Resolution { int width, height; };
#define g_resolutions    ((const Resolution *)0x00665B40) /* by mode; 1 = 800x600, the menus */
#define g_hwObjectsOff   GAME_VAR(int, 0x007B8E70)        /* GfxEngine reported hardware objects as not usable */
#define g_hwOff          GAME_VAR(int, 0x007B8E6C)        /* ... hardware rendering as not usable at all */
#define g_pGame          GAME_VAR(void *, 0x00A32A04)     /* the running game (NULL in the menus) */

/* std::string::append(const char *, size_t) of MSVCP60 */
#define MSVCP60_AppendN  ((MsvcString * (CC_THISCALL *)(MsvcString *, const char *, unsigned))IAT_PTR(0x005C13BC))

/* CGfxManager (original): the GUI graphics sets; set n is loaded when the dword at +0x88C + n * 0x10 is set */
#define GfxManager_ctor   ((void *(CC_THISCALL *)(void *, bool highColor, bool addOn, bool missionCD))0x00583AA0)
#define GfxManager_Init   ((bool (CC_THISCALL *)(void *))0x00583D80)
#define GfxManager_Unload ((void (CC_THISCALL *)(void *, int set))0x00587EA0)  /* -1: all */
#define GfxManager_Load   ((bool (CC_THISCALL *)(void *, int set, int a, int b, int c))0x00583F40)
#define GfxManager_Reload ((GfxReloadProc)0x00587BE0)                         /* GfxEngine's reload callback */
#define GFX_MANAGER_SIZE  0xCA8
static bool GfxSetLoaded(int set) { return *(int *)((char *)g_pGfxManager + 0x88C + set * 0x10) != 0; }
static void GfxUnloadIfLoaded(int set)
{
    if (GfxSetLoaded(set))
        GfxManager_Unload(g_pGfxManager, set);
}
static void GfxLoadIfNotLoaded(int set, int a)
{
    if (!GfxSetLoaded(set))
        GfxManager_Load(g_pGfxManager, set, a, 1, -1);
}

/* the map as GfxEngine reads it (logic.cpp has the same globals) */
#define g_mapSize        GAME_VAR(int, 0x006829A8)
#define g_mapLandscape   GAME_VAR(void *, 0x006829A0)
#define g_mapLayer2      GAME_VAR(uint16_t *, 0x006829A4)
#define g_mapObjectIds   GAME_VAR(uint16_t *, 0x00681E08)  /* object id per cell */
#define g_mapTerritory   GAME_VAR(uint16_t *, 0x009A4124)  /* per cell: index into g_territories */
#define g_territories    ((const uint8_t *)0x009040F8)     /* 0x14 bytes each; low nibble of the first dword: player slot */
#define g_objects        ((uint8_t *const *)0x00738A4C)    /* by object id */
#define g_pIconLayer     GAME_VAR(uint8_t *, 0x00681CEC)
#define g_pMapVisibility GAME_VAR(void *, 0x0066063C)

/* players: 0x30 bytes each from 0x7D19B4 (+0 race, +0x10 owner id), the local player at 0x7D2080 */
#define g_localPlayerIdx GAME_VAR(int, 0x007D2080)
#define PLAYER_INT(i, off) GAME_VAR(int, 0x007D19B4 + (i) * 0x30 + (off))

/* minimap colours (12 bytes each) and switches */
struct MiniMapColor { uint32_t c[3]; };
#define g_miniMapColor   GAME_VAR(MiniMapColor, 0x00681E10)        /* the callback's result */
#define g_playerColors   ((const MiniMapColor *)0x007D1404)       /* by player; [12] = other objects */
#define g_groundColors   ((const MiniMapColor *)0x007D1520)       /* by player slot of the territory */
#define g_miniMapLayerOn ((const int *)0x007D1508)                /* by category; [3] = territories */
#define g_miniMapCategory ((const int *)0x007D1790)               /* object kind (+0x0A) -> category, 1 = player colour */

static void Fatal(const char *text) { MessageBoxA(g_hMainWnd, text, "S4", MB_ICONWARNING); }

/* ------------------------------------------------------------------------ */
/* creation and configuration                                                */
/* ------------------------------------------------------------------------ */

/* 0x4EC130 */
bool CC_CDECL S4R_InitGfxEngine()
{
    if (GetGfxInterfaceVersion() != GFX_INTERFACE_VERSION) {
        MessageBoxA(g_hMainWnd, "Wrong version of gfx engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of gfx engine!");
        /* bug of the original kept: success is returned without an engine */
        return true;
    }
    memset(&g_renderCfg, 0, sizeof(SGfxRenderConfiguration));
    void *mem      = game_new(0x28);
    g_pGfxEngine   = mem ? IGfxEngine_ctor(mem) : NULL;
    crt_controlfp(0xA031F, 0x30F031F); /* 53-bit precision, round to nearest, exceptions masked */
    g_pGfxEngine->SetTriangleSize(0x180000);
    g_pGfxEngine->SetCameraMode(1);
    g_pGfxEngine->SetScrollOffsets(0, 0);
    g_pGfxEngine->EnableMiniMap(true, 0xF, 8, NULL);
    if (S4R_SetupRenderConfig(false, true)) {
        S4R_Log("gfx engine created, %dx%d, mode %d, flags %02X", g_renderCfg.width, g_renderCfg.height,
                g_renderCfg.mode, g_renderCfg.flags);
        return true;
    }
    IGfxEngine *engine = g_pGfxEngine;
    if (engine) {
        IGfxEngine_dtor(engine);
        game_delete(engine);
    }
    g_pGfxEngine = NULL;
    return false;
}

/* the messages when nothing works (English and German, in the game's data) */
#define kSwDirectX ((const char *)0x0065CF08) /* "Software 3D: The Settlers IV needs at least DirectX7.0 ..." */
#define kSwError   ((const char *)0x0065CEA0) /* "Software 3D: Error initializing Graphic Interface! ..." */
#define kHwDirectX ((const char *)0x0065CDB4) /* "Hardware 3D: The Settlers IV needs at least DirectX7.0 ..." */
#define kHwError   ((const char *)0x0065CD4C) /* "Hardware 3D: Error initializing Graphic Interface! ..." */

/* error codes 1..4 and 6 of InitEngine mean "DirectX missing" */
static bool IsDirectXError(int e) { return e > 0 && (e <= 4 || e == 6); }

/* 0x4EC270: rebuild = false creates the render environment (InitEngine), true changes it.
   allowGuiMode: the menus run in 800x600 (the configured resolution is kept for the game) */
bool CC_CDECL S4R_SetupRenderConfig(bool rebuild, bool allowGuiMode)
{
    SGfxRenderConfiguration &cfg = g_renderCfg;
    POINT origin = {0, 0};
    RECT  rc     = {0, 0, 0, 0};

    /* quirk of the original kept: "Fullscreen" is set to 1 every time, so the windowed paths of this
       file never run (unless the config is changed while this runs) */
    g_cfgFullscreen = 1;
    S4R_SaveGameSettings();
    cfg.fullscreen = g_cfgFullscreen != 0;
    int mode       = g_cfgGfxMode;
    if (allowGuiMode) {
        cfg.guiMode = g_pGame == NULL;
        cfg.mode    = cfg.guiMode ? 1 : mode;
    } else {
        cfg.guiMode = false;
    }
    S4R_SetWindowStyles();
    ClientToScreen(g_hMainWnd, &origin);
    if (cfg.fullscreen)
        GetWindowRect(g_hMainWnd, &rc);
    else
        GetClientRect(g_hMainWnd, &rc);
    cfg.isNT4 = g_sysInfo_osType == 10;
    cfg.hwnd  = g_hMainWnd;
    if (cfg.guiMode) {
        cfg.width  = g_resolutions[1].width;
        cfg.height = g_resolutions[1].height;
    } else {
        cfg.width  = rc.right - rc.left;
        cfg.height = rc.bottom - rc.top;
    }
    cfg.x = origin.x;
    cfg.y = origin.y;

    uint32_t flags = cfg.flags;
    flags = g_cfgFiltering == 1 ? flags | GFX_CFG_FILTERING : flags & ~GFX_CFG_FILTERING;
    flags = g_cfgLandscapeHw == 1 ? flags | GFX_CFG_LANDSCAPE_HW : flags & ~GFX_CFG_LANDSCAPE_HW;
    flags = g_cfgObjectHw == 1 ? flags | GFX_CFG_OBJECT_HW : flags & ~GFX_CFG_OBJECT_HW;
    flags = g_cfgTextureQuality != 0 ? flags | GFX_CFG_TEXTURE_HQ : flags & ~GFX_CFG_TEXTURE_HQ;
    flags = g_cfgPureSoftware != 0 ? flags | GFX_CFG_PURE_SW : flags & ~GFX_CFG_PURE_SW;
    flags = g_cfgForceBlit != 0 ? flags | GFX_CFG_FORCE_BLIT : flags & ~GFX_CFG_FORCE_BLIT;
    cfg.flags = flags;

    int  swError = 0, hwError = 0, hwInfo = 0;
    bool ok;
    if (rebuild) {
        ok = g_pGfxEngine->RebuildRenderEnvironment(cfg);
    } else {
        ok = g_pGfxEngine->InitEngine(cfg, g_sysInfo_hasMMX == 1, swError, hwError, hwInfo);
        if (hwInfo == 0x1B) {
            S4R_Trace("GameStateHandler: HARDWARE OBJECTS IS DISABLED!");
            g_hwObjectsOff = 1;
        }
        if (hwError != 0) {
            S4R_Trace("GameStateHandler: HARDWARE IS COMPLETELY DISABLED!");
            g_hwOff        = 1;
            g_hwObjectsOff = 1;
        }
    }

    if (!ok) {
        /* tell the menus (event 0x6E, wParam 1: hardware error 0x1A), then fall back to software
           rendering in 800x600 with high texture quality */
        CEvn_Event ev(0x6E, hwError == 0x1A ? 1 : 0, 0);
        g_pEventEngine->SendAMessage(ev);
        S4R_Trace("CGameStateHandler.cpp: Gamesettings reduced to default. Stored gfx settings won't work !!");
        cfg.flags  = (cfg.flags & ~(GFX_CFG_FILTERING | GFX_CFG_LANDSCAPE_HW | GFX_CFG_OBJECT_HW)) | GFX_CFG_TEXTURE_HQ;
        cfg.mode   = 1;
        cfg.width  = g_resolutions[1].width;
        cfg.height = g_resolutions[1].height;
        mode       = 1;
        if (!g_pGfxEngine->RebuildRenderEnvironment(cfg)) {
            MsvcString text;
            text.InitEmpty();
            S4R_Trace("ERROR: GfxEngine could not be initialized: SWError %d, HWError %d!", swError, hwError);
            const char *sw = IsDirectXError(swError) ? kSwDirectX : kSwError;
            const char *hw = IsDirectXError(hwError) ? kHwDirectX : kHwError;
            MSVCP60_AppendN(&text, sw, (unsigned)strlen(sw));
            MSVCP60_AppendN(&text, "\n\n", 2);
            MSVCP60_AppendN(&text, hw, (unsigned)strlen(hw));
            Fatal(text.CStr());
            crt_exit(0);
        }
    }

    /* the engine runs the menus in 800x600, but the configuration keeps the game's resolution */
    cfg.mode = mode;
    if (g_pGuiEngine)
        g_pGuiEngine->Resize(-1, -1, -1, -1);
    g_cfgGfxMode = cfg.mode;
    S4R_SaveGameSettings();
    g_cfgFiltering = (cfg.flags & GFX_CFG_FILTERING) != 0;
    S4R_SaveGameSettings();
    g_cfgObjectHw = (cfg.flags & GFX_CFG_OBJECT_HW) != 0;
    S4R_SaveGameSettings();
    g_cfgLandscapeHw = (cfg.flags & GFX_CFG_LANDSCAPE_HW) != 0;
    S4R_SaveGameSettings();
    g_cfgTextureQuality = (cfg.flags & GFX_CFG_TEXTURE_HQ) != 0;
    S4R_SaveGameSettings();
    return true;
}

/* 0x4ED2B0 */
void CC_CDECL S4R_SetWindowStyles()
{
    const SGfxRenderConfiguration &cfg = g_renderCfg;
    LONG style = GetWindowLongA(g_hMainWnd, GWL_STYLE);
    if (cfg.guiMode && !cfg.fullscreen) {
        style = (style & ~(WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_THICKFRAME | WS_SYSMENU)) | WS_CAPTION;
        S4R_Trace("GameStateHandler.cpp: Set GUI Window Styles...");
    } else if (cfg.fullscreen) {
        style = ((style | WS_POPUP) & ~WS_OVERLAPPEDWINDOW & ~WS_SYSMENU) | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    } else {
        style = ((style | WS_OVERLAPPEDWINDOW) & ~WS_POPUP & ~WS_SYSMENU) | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    }
    SetWindowLongA(g_hMainWnd, GWL_STYLE, style);

    int w, h;
    if (cfg.fullscreen) {
        w = g_resolutions[cfg.mode].width;
        h = g_resolutions[cfg.mode].height;
    } else {
        if (cfg.guiMode) {
            w = g_resolutions[cfg.mode].width;
            h = g_resolutions[cfg.mode].height;
        } else {
            w = g_cfgWindowWidth;
            h = g_cfgWindowHeight;
        }
        if (!SetWindowPos(g_hMainWnd, NULL, 0, 0, w, h, 0))
            S4R_Trace("GameStateHandler.cpp: SetWindowPos() failed");
        if (!SetWindowPos(g_hMainWnd, NULL, 0, 0, w, h, 0))
            S4R_Trace("GameStateHandler.cpp: 2nd SetWindowPos() failed");
        /* make the client area w x h: add the frame */
        RECT rc;
        GetClientRect(g_hMainWnd, &rc);
        h = 2 * h - rc.bottom + rc.top;
        w = 2 * w - rc.right + rc.left;
    }
    SetWindowPos(g_hMainWnd, NULL, 0, 0, w, h, SWP_FRAMECHANGED);
    S4R_Trace("GameStateHandler.cpp: New window size. Width %d, Height %d!", w, h);
}

/* 0x4EC900 */
bool CC_CDECL S4R_InitGfxManager()
{
    int bits = g_pGfxEngine->GetGfxMode();
    if (bits == 0) {
        S4R_Trace("Error getting BIT MODE from Graphic Engine!");
        return false;
    }
    void *mem = game_new(GFX_MANAGER_SIZE);
    void *mgr = NULL;
    if (mem) {
        bool missionCD = g_pMissionCD2->IsAvailable() || g_pMissionCD3->IsAvailable();
        bool addOn     = g_pAddOn->IsAvailable();
        mgr            = GfxManager_ctor(mem, bits == 2, addOn, missionCD);
    }
    g_pGfxManager = mgr;
    /* bug of the original kept: Init is called on a failed allocation (NULL) too */
    if (!GfxManager_Init(mgr)) {
        void *obj = g_pGfxManager;
        if (obj) {
            FUN_00583c30_GfxManager_dtor(obj);
            game_delete(obj);
        }
        g_pGfxManager = NULL;
        return false;
    }
    if (g_pGame == NULL) {
        GfxManager_Load(g_pGfxManager, 0, 9, 1, -1); /* the menus */
    } else {
        GfxManager_Load(g_pGfxManager, 1, 8, 1, -1); /* the game: common set, Roman set */
        GfxManager_Load(g_pGfxManager, 9, 9, 1, -1);
    }
    g_pGfxEngine->SetReloadCallback(GfxManager_Reload);
    g_pGfxEngine->SetOwnerIDCallback(S4R_GfxOwnerId);
    return true;
}

/* 0x4ECBC0: is resolution `mode` possible with the current configuration? */
bool CC_CDECL S4R_CheckGfxMode(int mode)
{
    SGfxRenderConfiguration cfg = g_renderCfg;
    cfg.mode                    = mode;
    return g_pGfxEngine->CheckRenderConfiguration(cfg);
}

/* 0x4ECC90: after a state change between the menus and the game (or mode = new resolution):
   rebuild the render environment, the window and the GUI graphics sets */
bool CC_CDECL S4R_SetGuiGfxMode(int mode)
{
    bool                    noGame = g_pGame == NULL;
    SGfxRenderConfiguration old    = g_renderCfg;
    if (g_pEventEngine)
        g_pEventEngine->InputBlocked() = 1;
    if (mode != -1)
        g_renderCfg.mode = mode;
    bool ok = S4R_SetupRenderConfig(true, true);
    if (mode != -1)
        g_renderCfg.mode = old.mode;
    if (!ok) {
        if (g_pEventEngine)
            g_pEventEngine->InputBlocked() = 0;
        S4R_Trace("GameStateHandler: Error rebuilding Gfx Engine!");
        return false;
    }

    RECT rc;
    if (g_cfgFullscreen)
        GetWindowRect(g_hMainWnd, &rc);
    else
        GetClientRect(g_hMainWnd, &rc);
    if (!g_renderCfg.fullscreen && old.fullscreen) {
        /* from fullscreen to a window */
        S4R_SetWindowStyles();
        GetClientRect(g_hMainWnd, &rc);
        POINT origin = {0, 0};
        ClientToScreen(g_hMainWnd, &origin);
        g_renderCfg.height = rc.bottom - rc.top;
        g_renderCfg.width  = rc.right - rc.left;
        g_renderCfg.y      = origin.y;
        g_renderCfg.x      = origin.x;
        g_pGfxEngine->RebuildRenderEnvironment(g_renderCfg);
    }
    if (((old.flags & GFX_CFG_OBJECT_HW) != 0) != ((g_renderCfg.flags & GFX_CFG_OBJECT_HW) != 0)) {
        GfxManager_Unload(g_pGfxManager, -1);
        GfxManager_Init(g_pGfxManager);
    }

    /* the GUI sets: 0 menus, 9 Romans, 0x13 Vikings, 0x1D Mayans, 0x27 Trojans, 1 common in-game set;
       0x12, 0x1C and 0x28 are unloaded as well */
    if (noGame) {
        static const int unload[] = {0x27, 9, 0x13, 0x1D, 1, 0x28};
        for (int set : unload)
            GfxUnloadIfLoaded(set);
        GfxLoadIfNotLoaded(0, 9);
    } else {
        int race = PLAYER_INT(g_localPlayerIdx, 0);
        if (race == 1) { /* Vikings */
            static const int unload[] = {0x1C, 0x12, 0, 9, 0x1D, 0x27, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(0x13, 9);
        } else if (race == 2) { /* Mayans */
            static const int unload[] = {0x1C, 0x12, 0, 9, 0x13, 0x27, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(0x1D, 9);
        } else if (race == 4) { /* Trojans */
            static const int unload[] = {0x1C, 0x12, 0, 9, 0x13, 0x1D, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(0x27, 9);
        } else { /* Romans (and everything else) */
            static const int unload[] = {0x1C, 0x12, 0, 0x13, 0x1D, 0x27, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(9, 9);
        }
        GfxLoadIfNotLoaded(1, 8);
    }

    /* bug of the original kept: no test for NULL here, unlike above */
    g_pEventEngine->InputBlocked() = 0;
    if (g_pGuiEngine) {
        g_pGuiEngine->Resize(rc.left, rc.top, rc.right, rc.bottom);
        if (g_pGuiEngine) {
            CEvn_Event ev(0x272, (unsigned)(uintptr_t)&rc, 0);
            g_pEventEngine->SendAMessage(ev);
        }
    }
    if (g_pGame) {
        ((void (CC_THISCALL *)(void *))0x004CA8C0)(g_pGame);
        ((void (CC_THISCALL *)(void *))0x004CA9F0)(g_pGame);
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* the game's frame and map layers                                           */
/* ------------------------------------------------------------------------ */

/* 0x4C6110 */
bool CStateGame::DrawGame()
{
    DWORD start  = timeGetTime();
    bool  ok     = g_pGfxEngine->RenderFrame(false, false);
    FrameDrawn() = 1;
    RenderTime() = timeGetTime() - start;
    return ok;
}

/* 0x4C64B0 */
void CStateGame::SetupMapLayers()
{
    g_pGfxEngine->SetGfxLayerAccess(g_mapSize, g_mapLandscape);
    g_pGfxEngine->SetObjectLayerAccess(S4R_GfxObjectInfo, g_mapObjectIds, g_mapLayer2);
    g_pGfxEngine->SetMiniMapColorCallback(S4R_GfxMiniMapColor);
    g_pGfxEngine->SetIconCallbacks(S4R_GfxIconSelect, S4R_GfxIconGet);
    g_pGfxEngine->EnableIconLayer(false);
    ((void (CC_THISCALL *)(void *))VFUNC(g_pMapVisibility, 4))(g_pMapVisibility);
}

/* 0x476D00: what GfxEngine draws for an object: the object's vfunc 5 */
SGfxObjectInfo *CC_FASTCALL S4R_GfxObjectInfo(unsigned id, int unused)
{
    void *obj = g_objects[id];
    return ((SGfxObjectInfo * (CC_THISCALL *)(void *)) VFUNC(obj, 5))(obj);
}

static SGfxColor *SetMiniMapColor(const MiniMapColor &c)
{
    g_miniMapColor = c;
    return (SGfxColor *)&g_miniMapColor;
}

/* 0x402DD0: colour of a map cell on the minimap, NULL = landscape */
SGfxColor *CC_FASTCALL S4R_GfxMiniMapColor(unsigned cell)
{
    unsigned id = g_mapObjectIds[cell];
    const uint8_t *obj;
    if (id != 0 && (obj = g_objects[id]) != NULL && (obj[0x20] & 0xF0) != 0) {
        uint32_t flags = *(const uint32_t *)(obj + 0x14);
        if (flags & 0x10000000) {
            int category = g_miniMapCategory[obj[0x0A]];
            if (g_miniMapLayerOn[category] != 0) {
                if (category != 1)
                    return SetMiniMapColor(g_playerColors[12]);
                return SetMiniMapColor(g_playerColors[g_localPlayerIdx]);
            }
        } else {
            unsigned owner = obj[0x20] >> 4;
            unsigned kind  = obj[0x0A];
            if ((flags & 0xF) != 0 && kind == 1)
                kind = 0x16;
            int category = g_miniMapCategory[kind];
            if (g_miniMapLayerOn[category] != 0) {
                if (category != 1)
                    return SetMiniMapColor(g_playerColors[12]);
                return SetMiniMapColor(g_playerColors[owner]);
            }
        }
    }
    if (g_miniMapLayerOn[3] == 0)
        return NULL;
    unsigned slot = *(const uint32_t *)(g_territories + g_mapTerritory[cell] * 0x14) & 0xF;
    if (slot == 0)
        return NULL;
    return SetMiniMapColor(g_groundColors[slot]);
}

/* 0x402F20 / 0x402F30: the icon layer, a sorted list {key, next, icon byte} per list index */
void CC_FASTCALL S4R_GfxIconSelect(int list) { *(int *)(g_pIconLayer + 0x14) = list; }

uint8_t CC_FASTCALL S4R_GfxIconGet(unsigned key)
{
    uint8_t  *layer = g_pIconLayer;
    uint8_t **lists = *(uint8_t ***)(layer + 8);
    uint8_t *&node  = *(uint8_t **)(layer + 0x24);
    node            = *(uint8_t **)(lists[*(int *)(layer + 0x14)] + 4);
    while (*(unsigned *)node < key)
        node = *(uint8_t **)(node + 4);
    if (*(unsigned *)node == key)
        return node[8];
    return layer[0x28];
}

/* 0x402F90: owner id of a cell's territory (player slot + 1 of the player table) */
int CC_FASTCALL S4R_GfxOwnerId(int cell)
{
    unsigned slot = *(const uint32_t *)(g_territories + g_mapTerritory[cell] * 0x14) & 0xF;
    return PLAYER_INT(slot, 0x10) + 1;
}

/* ------------------------------------------------------------------------ */
/* thunks for the hooks                                                       */
/* ------------------------------------------------------------------------ */

bool CC_THISCALL S4R_CStateGame_DrawGame(CStateGame *self) { return self->DrawGame(); }
void CC_THISCALL S4R_CStateGame_SetupMapLayers(CStateGame *self) { self->SetupMapLayers(); }
