/*
 * gamestate.c - CGameStateHandler::Init (engine start-up and first game states)
 * and the matching shutdown code.
 */
#include "s4.h"

/* g_stateList.insert(g_stateList.end(), GameState{func, param}) */
static void PushState(void *stateFunc, int param)
{
    GameState  state = {stateFunc, param};
    StateNode *where;
    FUN_004be800_StateList_Insert(g_stateList, &where, g_stateListHead, &state);
}

/* std::string value = config["COMMANDLINE"][key] (default `def`); return value == compareTo */
static bool CommandLineStringEquals(const char *key, const char *def, const char *compareTo, bool compareAsString)
{
    MsvcString defStr, cmpStr, value;
    bool       equal;

    if (compareAsString)
        MsvcString_Construct(&cmpStr, compareTo);
    MsvcString_Construct(&defStr, def);
    Config_GetString(g_pConfig, &value, "COMMANDLINE", key, &defStr);
    equal = compareAsString ? MSVCP60_EqStr(&value, &cmpStr) : MSVCP60_EqCStr(&value, compareTo);
    MsvcString_Destroy(&value);
    MsvcString_Destroy(&defStr);
    if (compareAsString)
        MsvcString_Destroy(&cmpStr);
    return equal;
}

/* 0x4eadf0 - CGameStateHandler::Init() */
bool CC_CDECL S4R_GameStateHandlerInit(void)
{
    StateNode *it;

    /* g_stateList.clear() */
    FUN_004ed850_StateList_Erase(g_stateList, &it, g_stateListHead->next, g_stateListHead);
    g_stateListChanged = 0;
    FUN_004ec0d0();

    /* Leftovers of network test code: the results are computed but not used in the retail build. */
    (void)CommandLineStringEquals("nettest", "none", "host", false);
    (void)CommandLineStringEquals("nettest", "none", "client", false);
    (void)Config_GetInt(g_pConfig, "COMMANDLINE", "videoplay", 0);

    g_pMissionCD  = S4R_NewMissionCD();
    g_pAddOn      = S4R_NewAddOn();
    g_pMissionCD2 = S4R_NewMissionCD2();
    g_pMissionCD3 = S4R_NewMissionCD3();

    if (!FUN_004ec130_InitGfxEngine()) {
        S4R_Trace("INIT GFX-ENGINE FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-ENGINE COMPLETE");

    FUN_004e9060();
    S4R_Trace(FUN_004ec7b0_InitSoundEngine() ? "INIT SOUND-ENGINE COMPLETE" : "INIT SOUND-ENGINE FAILED");

    if (!FUN_004ec900_InitGfxManager()) {
        S4R_Trace("INIT GFX-MANAGER FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-MANAGER COMPLETE");

    if (!FUN_004eca70_InitRTCompiler()) {
        S4R_Trace("INIT GFX-RTCompiler FAILED");
        return false;
    }
    S4R_Trace("INIT GFX-RTCompiler COMPLETE");

    S4R_Trace(FUN_004ecb50_InitSoundManager() ? "INIT SOUND-MANAGER COMPLETE" : "INIT SOUND-MANAGER FAILED");

    /* system event handler (receives window/system events from the event engine) */
    void *handler = game_new(4);
    if (handler)
        handler = FUN_004e9f00_SystemHandler_ctor(handler);
    g_pSystemEventHandler = handler;
    IEventEngine_RegisterHandle(g_pEventEngine, handler);

    memset(g_netTable_7B6618, 0, 1000 * sizeof(int));
    g_netValue_7B65F0 = 5;

    /* started as a network game: straight to the main menu */
    if (Config_GetInt(g_pConfig, "COMMANDLINE", "netgame", 0)) {
        PushState(STATE_MAIN_MENU, 5);
        g_stateListChanged = 1;
        return true;
    }

    /* normal start: startup screen, optional intro videos, main menu */
    if (CommandLineStringEquals("gamemode", "normal", "normal", true)) {
        PushState(STATE_STARTUP, 0);
        g_stateListChanged = 1;
        if (g_cfgPlayIntro == 1) {
            PushState(STATE_VIDEO, 7);
            PushState(STATE_VIDEO, 1);
            PushState(STATE_VIDEO, 0);
        }
        PushState(STATE_MAIN_MENU, 0);
        return true;
    }

    /* any other "gamemode": start a game directly */
    void *game = game_new(0x4C4);
    if (game)
        game = FUN_004ed920_ctor(game);
    g_pDirectStartGame = game;
    if (!FUN_004eb620())
        return false;

    void *obj = game_new(0x18);
    if (obj)
        obj = FUN_0057c6b0_ctor(obj, 0);
    g_pObj_A32A38 = obj;
    FUN_0057c730(obj, 1, 1, *(int *)((char *)g_pDirectStartGame + 0x58), 0);

    PushState(STATE_DIRECT_GAME, 0);
    g_stateListChanged = 1;
    timeBeginPeriod(1);
    S4R_Trace(" MAIN INIT COMPLETE (CGameStateHandler::Init) ");
    return true;
}

/* 0x4eb4c0 - tear down engines and game objects */
void CC_CDECL S4R_Shutdown(void)
{
    if (g_pSoundEngine) {
        CppDeleteObject(g_pSoundEngine, 0);
        g_pSoundEngine = NULL;
    }
    if (g_pEventEngine)
        *((char *)g_pEventEngine + 0x1C) = 1; /* quit flag */
    if (g_pSystemEventHandler) {
        CppDeleteObject(g_pSystemEventHandler, 1);
        g_pSystemEventHandler = NULL;
    }
    if (g_pObj_A32A38) {
        CppDeleteObject(g_pObj_A32A38, 0);
        g_pObj_A32A38 = NULL;
    }
    if (g_pCurrentState) {
        CppDeleteObject(g_pCurrentState, 0);
        g_pCurrentState = NULL;
    }
    if (g_pGuiEngine) {
        void *gui = g_pGuiEngine;
        IGuiEngine_dtor(gui);
        game_delete(gui);
        g_pGuiEngine = NULL;
    }
    if (g_pGfxEngine) {
        void *gfx = g_pGfxEngine;
        IGfxEngine_dtor(gfx);
        game_delete(gfx);
        g_pGfxEngine = NULL;
    }
    if (g_pObj_A32A1C) {
        void *obj = g_pObj_A32A1C;
        FUN_00583c30_dtor(obj);
        game_delete(obj);
        g_pObj_A32A1C = NULL;
    }
    if (g_hStateModule) {
        FreeLibrary(g_hStateModule);
        g_hStateModule   = NULL;
        g_stateModuleAux = 0;
    }
    if (g_pObj_A32A20) {
        void *obj = g_pObj_A32A20;
        FUN_004f3410_dtor(obj);
        game_delete(obj);
        g_pObj_A32A20 = NULL;
    }
    if (g_pTextManager) {
        CppDeleteObject(g_pTextManager, 0);
        g_pTextManager = NULL;
    }

    void *mgr = FUN_0059b3d0();
    FUN_0059b4c0(*(void **)((char *)mgr + 4));

    if (g_pObj_7B875C) {
        game_delete(g_pObj_7B875C);
        g_pObj_7B875C = NULL;
    }
    FUN_004cb520();
    FUN_0057e9a0();
    timeEndPeriod(1);
}

/* 0x583250 - shutdown, destroy the event engine and the main window */
void CC_CDECL S4R_Cleanup(void)
{
    S4R_Shutdown();
    if (g_pEventEngine) {
        CppDeleteObject(g_pEventEngine, 0);
        g_pEventEngine = NULL;
    }
    DestroyWindow(g_hMainWnd);
}

/* CEvn_Event as laid out by EventEngine.dll */
typedef struct EvnEvent {
    void    *vtable; /* CEvn_Event::`vftable' */
    unsigned type;
    unsigned wParam;
    unsigned lParam;
    unsigned extra;
    uint8_t  handled;
} EvnEvent;

#define EVN_MOUSE_POSITION 0x15

/*
 * 0x4eab90 - one iteration of the main loop.
 *  - every 100 ms: send the cursor position to the event engine
 *  - when the state list changed: destroy the current state and create the next
 *    one from the front of the list (its factory gets the state's parameter)
 *  - dispatch window messages, update the sound engine, run the current state
 * Returns false to end the program.
 */
bool CC_CDECL S4R_GameLoopTick(void)
{
    if (g_screenshotRequested)
        FUN_004e0660_SaveScreenshot();

    if (g_lastMouseTick == 0) {
        g_lastMouseTick = timeGetTime();
    } else {
        DWORD now = timeGetTime();
        if (now - g_lastMouseTick >= 100) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(g_hMainWnd, &pt);

            EvnEvent ev;
            ev.vtable  = CEvn_Event_vftable;
            ev.type    = EVN_MOUSE_POSITION;
            ev.lParam  = (pt.y << 16) + pt.x;
            ev.wParam  = 0;
            ev.handled = 0;
            void **target = g_pEventEngine ? *(void ***)((char *)g_pEventEngine + 0x18) : NULL;
            ev.extra = target ? (unsigned)(uintptr_t)*target : 0;
            IEventEngine_SendAMessage(g_pEventEngine, &ev);

            /* keep a steady 100 ms rhythm unless more than 10 ms behind */
            if (now - g_lastMouseTick - 100 < 10)
                g_lastMouseTick += 100;
            else
                g_lastMouseTick = now - 10;
        }
    }

    if (g_stateListChanged) {
        g_stateListChanged = 0;
        *((char *)g_pEventEngine + 0x1C) = 1; /* block input while switching */
        if (g_pCurrentState) {
            CppDeleteObject(g_pCurrentState, 0);
            g_pCurrentState = NULL;
        }
        if (g_stateCount == 0)
            return false;

        StateNode *node = g_stateListHead->next;
        g_pCurrentState = ((void *(CC_CDECL *)(int))node->value.stateFunc)(node->value.param);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        game_delete(node);
        g_stateCount--;
        if (!g_pCurrentState)
            return false;
        *((char *)g_pEventEngine + 0x1C) = 0;
    }

    if (!IEventEngine_DispatchSystemMessages(g_pEventEngine))
        return false;
    if (g_quitRequested)
        return false;
    if (g_pSoundEngine)
        ISoundEngine_Perform(g_pSoundEngine);
    if (!g_pCurrentState)
        return true;
    if (g_pGfxEngine && g_pGuiEngine && IGfxEngine_IsGfxEngineRebuilded(g_pGfxEngine))
        IGuiEngine_Resize(g_pGuiEngine, -1, -1, -1, -1);
    return ((bool (CC_THISCALL *)(void *))VFUNC(g_pCurrentState, 1))(g_pCurrentState);
}
