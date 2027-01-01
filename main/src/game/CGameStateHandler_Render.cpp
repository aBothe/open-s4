/**
 * @file CGameStateHandler_Render.cpp
 * @brief CGameStateHandler, the render part of S4_Main
 * @details
 *   Creating GfxEngine.dll's IGfxEngine (0x4EC130); the render configuration from the settings and the window with its
 *   fallbacks and error messages (0x4EC270); window styles and size (0x4ED2B0); the GUI graphics manager (0x4EC900);
 *   checking and switching resolutions, and between menus and game, with the GUI graphics sets of the local player's
 *   race (0x4ECBC0, 0x4ECC90); drawing a game frame (CStateGame::DrawGame, 0x4C6110); and the map callbacks that
 *   GfxEngine calls: map arrays (0x4C64B0), object layer (0x476D00), minimap colours (0x402DD0), icon layer
 *   (0x402F20 / 0x402F30) and owner ids (0x402F90). GfxEngine.dll itself and the objects' own drawing data
 *   (vfunc 5) stay original.
 */

/*
 * CGameStateHandler_Render.cpp - CGameStateHandler, the render part: creating and configuring GfxEngine.dll's
 * IGfxEngine, the GUI graphics manager, switching between the 800x600 menus and the game
 *
 *   0x4EC130  create the IGfxEngine (interface version 0xE5) and initialise it    -> g_pGfxEngine
 *   0x4EC270  fill the render configuration (0x7B9398) from the settings and the window, then
 *             InitEngine or RebuildRenderEnvironment; on failure fall back to the defaults
 *             (software, 800x600) and as a last resort show a message and exit
 *   0x4ED2B0  window styles and size for fullscreen / the windowed menus / the windowed game
 *   0x4EC900  create the CGfxManager (GUI graphics sets)                          -> g_pGfxManager
 *   0x4ECBC0  can GfxEngine run a resolution?  0x4ECC90  switch to the menus or the game (resolution,
 *             window, the GUI sets of the local player's race)
 *
 * GfxEngine.dll (the renderer itself) and the CGfxManager class stay original.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/CGameStateHandler_Render.hpp"
#include "game/states/CStateGame_Render.hpp"
#include "util/Traces.hpp"
#include "util/SAppGlobals.hpp"
#include "util/SSystemInfo.hpp"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"
#include "engine/IGuiEngine.hpp"
#include "addons/CMissionCD2.hpp"
#include "addons/CMissionCD3.hpp"
#include "addons/CAddOn.hpp"
#include "resources/CGfxManager.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/Log.hpp"
#include "util/BoundedText.hpp"
using resources::CGfxManager;
using engine::IGfxEngine;
#include "engine/gfxengine/GfxStaticInit.hpp"
#include "engine/IEventEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "config/CConfigManager.hpp"
#include "game/CGameStateHandler.hpp"
#include "msvc6_crt.h"
#include "game/RaceKind.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

using engine::gfxengine::opengl::VirtualScreen;
using engine::SGfxRenderConfiguration;
using engine::CEvn_Event;

/* the graphics configuration the engine was created with (0x7B9398), read on each use */
static SGfxRenderConfiguration &RenderConfig()
{
    return ::game::CGameStateHandler::RenderConfiguration();
}
/* CGfxManager (CGfxManager.cpp): the graphics files; file n is loaded when its images are */
static bool GfxSetLoaded(int set) { return resources::CGfxManager::Current()->gfx[set].data != NULL; }
static void GfxUnloadIfLoaded(int set)
{
    if (GfxSetLoaded(set))
        resources::CGfxManager::Current()->DisableGfxFile(set);
}
static void GfxLoadIfNotLoaded(int set, int a)
{
    if (!GfxSetLoaded(set))
        resources::CGfxManager::Current()->EnableGfxFile(set, a, true, -1);
}

/* the map as GfxEngine reads it (CLogic.cpp has the same globals) */


/* minimap colours (12 bytes each) and switches */

static void Fatal(const char *text) { util::ShowMessage(util::SAppGlobals::MainWindow(), text, "S4", MB_ICONWARNING); }

/* whether the monitor has a display mode of this size (32 bit, as the rebuild's DirectDraw enumerates them) */
static bool IsMonitorSize(int width, int height)
{
    DEVMODEA mode = {};
    mode.dmSize = sizeof mode;
    for (DWORD i = 0; EnumDisplaySettingsA(NULL, i, &mode); ++i) {
        if (mode.dmBitsPerPel == 32 && static_cast<int>(mode.dmPelsWidth) == width && static_cast<int>(mode.dmPelsHeight) == height)
            return true;
    }
    return false;
}

/* not part of the original: screen settings that cannot work are corrected, saved and reported before the engine is made.
 * An illegal Screenmode becomes the menus' mode; in mode 4 an unusable WindowWidth x WindowHeight becomes the size of the
 * desktop */
static void CorrectScreenSettings()
{
    using engine::ScreenMode;
    char text[512];
    ScreenMode::Id &mode = ::config::CConfigManager::GfxMode();
    if (!ScreenMode::IsLegal(mode)) {
        util::FormatText(text, "Screenmode = %d in Config\\GameSettings.cfg is not a screen mode (0 to %d).\n\nIt has been set to %d.",
                  static_cast<int>(mode), ScreenMode::kCount - 1, static_cast<int>(ScreenMode::kMenu800x600));
        mode = ScreenMode::kMenu800x600;
    } else if (mode == ScreenMode::kConfigured) {
        int &width = ::config::CConfigManager::WindowWidth();
        int &height = ::config::CConfigManager::WindowHeight();
        const ScreenMode minimum = ScreenMode::Of(ScreenMode::kMenu800x600);
        const bool tooSmall = width < minimum.width || height < minimum.height;
        if (!tooSmall && IsMonitorSize(width, height))
            return;
        DEVMODEA desktop = {};
        desktop.dmSize = sizeof desktop;
        if (!EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &desktop))
            return;
        util::FormatText(text, "The screen size %d x %d (WindowWidth and WindowHeight in Config\\GameSettings.cfg) cannot be used: %s."
                        "\n\nIt has been set to the size of the desktop, %d x %d.",
                  width, height, tooSmall ? "it is smaller than 800 x 600" : "the monitor does not offer it",
                  static_cast<int>(desktop.dmPelsWidth), static_cast<int>(desktop.dmPelsHeight));
        width = static_cast<int>(desktop.dmPelsWidth);
        height = static_cast<int>(desktop.dmPelsHeight);
    } else {
        return;
    }
    S4R_SaveGameSettings();
    util::ShowMessage(util::SAppGlobals::MainWindow(), text, "S4", MB_ICONWARNING | MB_SETFOREGROUND);
}

/* ------------------------------------------------------------------------ */
/* creation and configuration                                                */
/* ------------------------------------------------------------------------ */

/* 0x4EC130 */
bool CC_CDECL S4R_InitGfxEngine()
{
    if (engine::IGfxEngine::InterfaceVersion() != GFX_INTERFACE_VERSION) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Wrong version of gfx engine!", "Error:", MB_ICONWARNING);
        S4R_Trace("Wrong version of gfx engine!");
        /* bug of the original kept: success is returned without an engine */
        return true;
    }
    CorrectScreenSettings();
    /* the engine's imports and static data are set up before the engine object is made */
    engine::gfxengine::GfxStaticInit::RunOnce();
    memset(&RenderConfig(), 0, sizeof(SGfxRenderConfiguration));
    void *mem      = game_new(0x28);
    engine::IGfxEngine::Current()   = mem ? engine::IGfxEngine::Construct(mem) : NULL;
    crt_controlfp(0xA031F, 0x30F031F); /* 24-bit precision, truncating, exceptions masked (as WinMain sets it) */
    engine::IGfxEngine::Current()->SetTriangleSize(0x180000);
    engine::IGfxEngine::Current()->SetCameraMode(1);
    engine::IGfxEngine::Current()->SetScrollOffsets(0, 0);
    engine::IGfxEngine::Current()->EnableMiniMap(true, 0xF, 8, NULL);
    if (S4R_SetupRenderConfig(false, true)) {
        S4R_Log("gfx engine created, %dx%d, mode %d, flags %02X", RenderConfig().width, RenderConfig().height,
                RenderConfig().mode, static_cast<uint32_t>(RenderConfig().flags));
        return true;
    }
    IGfxEngine *engine = engine::IGfxEngine::Current();
    if (engine) {
        engine->Destruct();
        util::Free(engine);
    }
    engine::IGfxEngine::Current() = NULL;
    return false;
}

/* the messages when nothing works (English and German, in the game's data) */
static const char *SwDirectXMessage()
{
    return "Software 3D: The Settlers IV needs at least DirectX7.0 for Windows 95/98/2000 or DirectX3.0 for Windows NT4.0\n"
        "Software 3D: Die Siedler IV ben\366tigt mindestens DirectX7.0 unter Windows 95/98/2000 und DirectX3.0 unter Windows NT 4.0!";
}
static const char *SwErrorMessage() { return "Software 3D: Error initializing Graphic Interface!\nSoftware 3D: Fehler beim Starten der Grafikausgabe!"; } /* "Software 3D: Error initializing Graphic Interface! ..." */
static const char *HwDirectXMessage()
{
    return "Hardware 3D: The Settlers IV needs at least DirectX7.0 for Windows 95/98/2000 or DirectX3.0 for Windows NT4.0\n"
        "Hardware 3D: Die Siedler IV ben\366tigt mindestens DirectX7.0 unter Windows 95/98/2000 und DirectX3.0 unter Windows NT 4.0!";
}
static const char *HwErrorMessage() { return "Hardware 3D: Error initializing Graphic Interface!\nHardware 3D: Fehler beim Starten der Grafikausgabe!"; } /* "Hardware 3D: Error initializing Graphic Interface! ..." */

/* error codes 1..4 and 6 of InitEngine mean "DirectX missing" */
static bool IsDirectXError(int e) { return e > 0 && (e <= 4 || e == 6); }

/* 0x4EC270: rebuild = false creates the render environment (InitEngine), true changes it.
   allowGuiMode: the menus run in 800x600 (the configured resolution is kept for the game) */
bool CC_CDECL S4R_SetupRenderConfig(bool rebuild, bool allowGuiMode)
{
    SGfxRenderConfiguration &cfg = RenderConfig();
    POINT origin = {0, 0};
    RECT  rc     = {0, 0, 0, 0};

    /* quirk of the original kept: "Fullscreen" is set to 1 every time, so the windowed paths of this
       file never run (unless the config is changed while this runs) */
    ::config::CConfigManager::Fullscreen() = 1;
    S4R_SaveGameSettings();
    cfg.fullscreen = ::config::CConfigManager::Fullscreen() != 0;
    engine::ScreenMode::Id mode = ::config::CConfigManager::GfxMode();
    if (allowGuiMode) {
        cfg.guiMode = game::states::game::CStateGame::Current() == NULL;
        cfg.mode    = cfg.guiMode ? engine::ScreenMode::kMenu800x600 : mode;
    } else {
        cfg.guiMode = false;
    }
    S4R_SetWindowStyles();
    VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &origin);
    if (cfg.fullscreen)
        VirtualScreen::GetWindowRect(util::SAppGlobals::MainWindow(), &rc);
    else
        VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rc);
    cfg.isNT4 = util::SSystemInfo::OsType() == 10;
    cfg.hwnd  = util::SAppGlobals::MainWindow();
    if (cfg.guiMode) {
        const engine::ScreenMode menu = engine::ScreenMode::Of(engine::ScreenMode::kMenu800x600);
        cfg.width  = menu.width;
        cfg.height = menu.height;
    } else {
        cfg.width  = rc.right - rc.left;
        cfg.height = rc.bottom - rc.top;
    }
    cfg.x = origin.x;
    cfg.y = origin.y;

    cfg.flags = (cfg.flags & GraphicsFlags::Unknown40) | ::config::CConfigManager::Graphics();
    int  softwareError = 0, hardwareError = 0, objectHardwareError = 0;
    bool ok;
    if (rebuild) {
        ok = engine::IGfxEngine::Current()->RebuildRenderEnvironment(cfg);
    } else {
        ok = engine::IGfxEngine::Current()->InitEngine(cfg, util::SSystemInfo::HasMMX() == 1, softwareError, hardwareError, objectHardwareError);
        if (objectHardwareError == 0x1B) {
            S4R_Trace("GameStateHandler: HARDWARE OBJECTS IS DISABLED!");
            game::CGameStateHandler::ObjectHardwareUnavailable() = 1;
        }
        if (hardwareError != 0) {
            S4R_Trace("GameStateHandler: HARDWARE IS COMPLETELY DISABLED!");
            game::CGameStateHandler::LandscapeHardwareUnavailable() = 1;
            game::CGameStateHandler::ObjectHardwareUnavailable() = 1;
        }
    }

    if (!ok) {
        /* tell the menus (event 0x6E, wParam 1: hardware error 0x1A), then fall back to software
           rendering in 800x600 with high texture quality */
        CEvn_Event ev(0x6E, hardwareError == 0x1A ? 1 : 0, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
        S4R_Trace("CGameStateHandler.cpp: Gamesettings reduced to default. Stored gfx settings won't work !!");
        cfg.Set(GraphicsFlags::TextureFiltering | GraphicsFlags::LandscapeHardware, false);
        cfg.Set(GraphicsFlags::HighTextureQuality, true);
        cfg.mode   = engine::ScreenMode::kMenu800x600;
        const engine::ScreenMode menu = engine::ScreenMode::Of(engine::ScreenMode::kMenu800x600);
        cfg.width  = menu.width;
        cfg.height = menu.height;
        mode       = engine::ScreenMode::kMenu800x600;
        if (!engine::IGfxEngine::Current()->RebuildRenderEnvironment(cfg)) {
            msvc6::MsvcString text;
            text.InitEmpty();
            S4R_Trace("ERROR: GfxEngine could not be initialized: SWError %d, HWError %d!", softwareError, hardwareError);
            const char *sw = IsDirectXError(softwareError) ? SwDirectXMessage() : SwErrorMessage();
            const char *hw = IsDirectXError(hardwareError) ? HwDirectXMessage() : HwErrorMessage();
            text.Append(sw, (unsigned)strlen(sw));
            text.Append("\n\n", 2);
            text.Append(hw, (unsigned)strlen(hw));
            Fatal(text.CStr());
            crt_exit(0);
        }
    }

    /* the engine runs the menus in 800x600, but the configuration keeps the game's resolution */
    cfg.mode = mode;
    if (engine::IGuiEngine::Current())
        engine::IGuiEngine::Current()->Resize(-1, -1, -1, -1);
    ::config::CConfigManager::GfxMode() = cfg.mode;
    S4R_SaveGameSettings();
    ::config::CConfigManager::SetGraphics(cfg.flags);
    S4R_SaveGameSettings();
    return true;
}

/* 0x4ED2B0 */
void CC_CDECL S4R_SetWindowStyles()
{
    const SGfxRenderConfiguration &cfg = RenderConfig();
    LONG style = GetWindowLongA(util::SAppGlobals::MainWindow(), GWL_STYLE);
    if (cfg.guiMode && !cfg.fullscreen) {
        style = (style & ~(WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_THICKFRAME | WS_SYSMENU)) | WS_CAPTION;
        S4R_Trace("GameStateHandler.cpp: Set GUI Window Styles...");
    } else if (cfg.fullscreen) {
        style = ((style | WS_POPUP) & ~WS_OVERLAPPEDWINDOW & ~WS_SYSMENU) | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    } else {
        style = ((style | WS_OVERLAPPEDWINDOW) & ~WS_POPUP & ~WS_SYSMENU) | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    }
    SetWindowLongA(util::SAppGlobals::MainWindow(), GWL_STYLE, style);

    int w, h;
    const engine::ScreenMode screen = engine::ScreenMode::Of(cfg.mode);
    if (cfg.fullscreen) {
        w = screen.width;
        h = screen.height;
    } else {
        if (cfg.guiMode) {
            w = screen.width;
            h = screen.height;
        } else {
            w = ::config::CConfigManager::WindowWidth();
            h = ::config::CConfigManager::WindowHeight();
        }
        if (!VirtualScreen::SetWindowPos(util::SAppGlobals::MainWindow(), NULL, 0, 0, w, h, 0))
            S4R_Trace("GameStateHandler.cpp: SetWindowPos() failed");
        if (!VirtualScreen::SetWindowPos(util::SAppGlobals::MainWindow(), NULL, 0, 0, w, h, 0))
            S4R_Trace("GameStateHandler.cpp: 2nd SetWindowPos() failed");
        /* make the client area w x h: add the frame */
        RECT rc;
        VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rc);
        h = 2 * h - rc.bottom + rc.top;
        w = 2 * w - rc.right + rc.left;
    }
    VirtualScreen::SetWindowPos(util::SAppGlobals::MainWindow(), NULL, 0, 0, w, h, SWP_FRAMECHANGED);
    S4R_Trace("GameStateHandler.cpp: New window size. Width %d, Height %d!", w, h);
}

/* 0x4EC900 */
bool CC_CDECL S4R_InitGfxManager()
{
    int bits = engine::IGfxEngine::Current()->GetGfxMode();
    if (bits == 0) {
        S4R_Trace("Error getting BIT MODE from Graphic Engine!");
        return false;
    }
    void        *mem = util::Alloc<CGfxManager>();
    CGfxManager *mgr = NULL;
    if (mem) {
        bool missionCD = addons::CMissionCD2::CallIsAvailable();
        if (!missionCD)
            missionCD = addons::CMissionCD3::Current()->IsAvailable();
        bool addOn     = addons::CAddOn::CallIsAvailable();
        mgr            = new (mem) CGfxManager(bits == 2, addOn, missionCD);
    }
    resources::CGfxManager::Current() = mgr;
    /* bug of the original fixed: Init was called on a failed allocation (NULL) too */
    if (!mgr || !mgr->Init()) {
        CGfxManager *obj = resources::CGfxManager::Current();
        if (obj) {
            obj->CGfxManager::~CGfxManager();
            util::Free(obj);
        }
        resources::CGfxManager::Current() = NULL;
        return false;
    }
    if (game::states::game::CStateGame::Current() == NULL) {
        resources::CGfxManager::Current()->EnableGfxFile(0, 9, true, -1); /* the menus */
    } else {
        resources::CGfxManager::Current()->EnableGfxFile(1, 8, true, -1); /* the game: common set, Roman set */
        resources::CGfxManager::Current()->EnableGfxFile(9, 9, true, -1);
    }
    engine::IGfxEngine::Current()->SetReloadCallback(S4R_GfxReload);
    engine::IGfxEngine::Current()->SetOwnerIDCallback(S4R_GfxOwnerId);
    return true;
}

/* 0x4ECBC0: is resolution `mode` possible with the current configuration? */
bool CC_CDECL S4R_CheckGfxMode(engine::ScreenMode::Id mode)
{
    SGfxRenderConfiguration cfg = RenderConfig();
    cfg.mode                    = mode;
    return engine::IGfxEngine::Current()->CheckRenderConfiguration(cfg);
}

/* 0x4ECC00 (cdecl, one argument: the graphics flags; ret 0; returns al): the same check as S4R_CheckGfxMode with the flags (+4)
   of the configuration replaced by the argument. The result is the bool that CheckRenderConfiguration returned. */
bool CC_CDECL S4R_CheckGfxFlags(GraphicsFlags flags)
{
    SGfxRenderConfiguration cfg = RenderConfig();
    cfg.flags                   = flags;
    return engine::IGfxEngine::Current()->CheckRenderConfiguration(cfg);
}

/* 0x4ECC40 (cdecl, one argument: a dword, tested for zero; ret 0; returns al): the check of the configuration with its first byte
   (f00, "always 0" in the settings) set to 1 when the argument is not zero, else 0. The meaning of f00 is not known: the name is
   the place it has. */
bool CC_CDECL S4R_CheckGfxFirstByte(uint32_t firstByteValue)
{
    SGfxRenderConfiguration cfg = RenderConfig();
    cfg.f00                     = static_cast<uint8_t>(firstByteValue != 0u ? 1u : 0u);
    return engine::IGfxEngine::Current()->CheckRenderConfiguration(cfg);
}

/* 0x4ECC90: after a state change between the menus and the game (or mode = new resolution):
   rebuild the render environment, the window and the GUI graphics sets */
bool CC_CDECL S4R_SetGuiGfxMode(engine::ScreenMode::Id mode)
{
    bool                    noGame = game::states::game::CStateGame::Current() == NULL;
    SGfxRenderConfiguration old    = RenderConfig();
    if (engine::IEventEngine::Current())
        engine::IEventEngine::Current()->locked = 1;
    if (mode != engine::ScreenMode::kUnchanged)
        RenderConfig().mode = mode;
    bool ok = S4R_SetupRenderConfig(true, true);
    if (mode != engine::ScreenMode::kUnchanged)
        RenderConfig().mode = old.mode;
    if (!ok) {
        if (engine::IEventEngine::Current())
            engine::IEventEngine::Current()->locked = 0;
        S4R_Trace("GameStateHandler: Error rebuilding Gfx Engine!");
        return false;
    }

    RECT rc;
    if (::config::CConfigManager::Fullscreen())
        VirtualScreen::GetWindowRect(util::SAppGlobals::MainWindow(), &rc);
    else
        VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rc);
    if (!RenderConfig().fullscreen && old.fullscreen) {
        /* from fullscreen to a window */
        S4R_SetWindowStyles();
        VirtualScreen::GetClientRect(util::SAppGlobals::MainWindow(), &rc);
        POINT origin = {0, 0};
        VirtualScreen::ClientToScreen(util::SAppGlobals::MainWindow(), &origin);
        RenderConfig().height = rc.bottom - rc.top;
        RenderConfig().width  = rc.right - rc.left;
        RenderConfig().y      = origin.y;
        RenderConfig().x      = origin.x;
        engine::IGfxEngine::Current()->RebuildRenderEnvironment(RenderConfig());
    }
    if (old.Has(GraphicsFlags::LandscapeAndObjectHardware) != RenderConfig().Has(GraphicsFlags::LandscapeAndObjectHardware)) {
        resources::CGfxManager::Current()->DisableGfxFile(-1);
        resources::CGfxManager::Current()->Init();
    }

    /* the GUI sets: 0 menus, 9 Romans, 0x13 Vikings, 0x1D Mayans, 0x27 Trojans, 1 common in-game set;
       0x12, 0x1C and 0x28 are unloaded as well */
    if (noGame) {
        static const int unload[] = {0x27, 9, 0x13, 0x1D, 1, 0x28};
        for (int set : unload)
            GfxUnloadIfLoaded(set);
        GfxLoadIfNotLoaded(0, 9);
    } else {
        int race = ::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).race;
        if (game::IsRace(race, game::RaceKind::Vikings)) { /* Vikings */
            static const int unload[] = {0x1C, 0x12, 0, 9, 0x1D, 0x27, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(0x13, 9);
        } else if (game::IsRace(race, game::RaceKind::Mayans)) { /* Mayans */
            static const int unload[] = {0x1C, 0x12, 0, 9, 0x13, 0x27, 0x28};
            for (int set : unload)
                GfxUnloadIfLoaded(set);
            GfxLoadIfNotLoaded(0x1D, 9);
        } else if (game::IsRace(race, game::RaceKind::Trojans)) { /* Trojans */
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
    engine::IEventEngine::Current()->locked = 0;
    if (engine::IGuiEngine::Current()) {
        engine::IGuiEngine::Current()->Resize(rc.left, rc.top, rc.right, rc.bottom);
        if (engine::IGuiEngine::Current()) {
            CEvn_Event ev(engine::EvnEventType::kScreenRect, (unsigned)(uintptr_t)&rc, 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
        }
    }
    if (game::states::game::CStateGame::Current()) {
        game::states::game::CStateGame::Current()->UpdateView(); /* 0x4CA8C0 */
        game::states::game::CStateGame::Current()->ResetViewRect(); /* 0x4CA9F0 */
    }
    return true;
}

/* 0x4e9060 - the number of resolution modes the GfxEngine can set (1..3), in g_possibleResolutions */
void CC_CDECL S4R_CountResolutions()
{
    ::game::CGameStateHandler::PossibleResolutions() = 1;
    for (;;) {
        if (!engine::IGfxEngine::Current()->IsResolutionPossible(static_cast<engine::ScreenMode::Id>(::game::CGameStateHandler::PossibleResolutions())))
            break;
        ::game::CGameStateHandler::PossibleResolutions()++;
        if (::game::CGameStateHandler::PossibleResolutions() > engine::ScreenMode::k1280x1024)
            break;
    }
    ::game::CGameStateHandler::PossibleResolutions()--;
}
