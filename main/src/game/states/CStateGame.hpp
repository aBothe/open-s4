/* game/states/CStateGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEGAME_HPP
#define S4R_CSTATEGAME_HPP

#include "game/InGameDialogState.hpp"
#include "config/ConfigVariables.hpp"
#include "engine/CursorShape.hpp"
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/states/SGameOptions.hpp"
#include "game/CPlayTimeReminder.hpp"
#include "game/CGameClock.hpp"
#include "game/CGameType.hpp"
#include "game/net/CMessageStacks.hpp"

/* The game result event (0x37): wParam = the winning team. It is the event that ends a game with a win: a victory
   condition sends it, and so does the chat cheat "!win". Per the project notes it is used for nothing else; the
   rebuilt code only reads it in CStateGame::HandleEvent (not checked against every sender in the original). */
#define EVENT_GAME_RESULT 0x37

class CLogicRingBuffer;

namespace game::states::game {
/* The running game (state factory 0x4C4850, vtable 0x5D8FB0). Still original except the function that
 * ends the game (CStateGame_Run.cpp), the constructor (Construct) and the factory (Create, CStateGame_Create.cpp); the accessors
 * return the members at the end of the class. */
class CStateGame final : public CGameState {
public:

    /* 0x4C4950 (thiscall, one stack argument that is not read; ret 4; returns this): the constructor, run on the block the
       state factory (0x4C4850) allocated. It builds the running game's members, loads the game (0x4E4710; a failure queues
       two states), sets the view on the local player and traces the game info. (CStateGame_Dtor.cpp) */
    explicit CStateGame(int unused);
    ~CStateGame() override; /* runs DestructBody (CStateGame_Dtor.cpp) */
    /* 0x4C4850 (cdecl, one stack argument; ret 0): the state factory (STATE_GAME). Allocates 0x238 bytes, runs Construct with
       the argument and returns its result; a failed allocation returns null. (CStateGame_Create.cpp) */
    static CGameState *CC_CDECL Create(int unused);
    /* 0x4C6F10 (thiscall, one stack argument: the GUI set; ret 4; returns true): builds the in-game GUI (the GUI engine, then the
       GUI event handler at 0xA32A30), registers the handler with the event engine and sends event 0x272 with the screen rectangle.
       (CStateGame_SetupGui.cpp; the name is a guess) */
    bool SetupGui(void *guiSet);
    /* 0x4C6150 (thiscall, no argument; ret 0): loads the GUI set of the local player's race, builds the GUI with SetupGui and sets
       the tooltips (CStateGame_GuiSet.cpp) */
    void LoadRaceGuiSet();
    /* 0x4E4710 (cdecl, no arguments; returns bool in al): the game load that creates the game's objects and runs the setup
       steps (CStateGame_InitGameRun.cpp). False when a save does not load. */
    static bool InitGameRun();
    /* members set or read by Construct and not decoded further (+0x24 to +0x58 lie in the clock object at +0x20) */
    uint32_t &Clock24() { return gameType.engineTickCounter; } /* the engines get its address as the tick counter */
    int     &MapSize28() { return gameType.mapSize; }
    uint8_t &Flag54() { return gameType.settingsFlag34; }           /* a game result is already known (guess) */
    int     &FieldCC() { return m_fieldCC; }
    int     &FieldD0() { return m_fieldD0; }
    uint8_t &FieldD8() { return m_fieldD8; }

    static RECT &SelRect() { static RECT value{}; return value; }
    static int &ChatMask() { return ::config::ConfigVariables::Value(::config::ConfigVariable::GAMESETTINGS_ChatMessageFilter); } /* the players the chat goes to, bit n = player n + 1 */
    static DWORD &DesyncTimeRandom() { static DWORD value{}; return value; }
    static DWORD &DesyncTimeUpdate() { static DWORD value{}; return value; }
    static uint8_t &ExtrasEconomyGame() { return ::game::InGameDialogState::Instance().extrasEconomyGame; } /* set when dialog 8 opens */
    static unsigned &RenderSkipLimit() { return reinterpret_cast<unsigned &>(::config::ConfigVariables::Value(::config::ConfigVariable::GFXOPTIONS_RenderSlice)); } /* render history below this: render although on time */
    static unsigned &CurrentTick() { static unsigned value{}; return value; } /* 0xA329FC */
    static engine::CursorShape &SavedCursor() { static engine::CursorShape value{}; return value; } /* 0x7B4590 */

    static CStateGame *&Current() { return reinterpret_cast<CStateGame *&>(::game::CGameClock::Current()); } /* 0xA32A04 (g_pGame, g_pGameClock): NULL in the menus */
    /* the game speed (0x652250): 0 = not running, 1 normal, 2 faster, n: 71/(n-1) ms, 99 = redraw once */
    static int &GameSpeed() { static int value = 1; return value; }
    bool Run() override; /* 0x4c54a0: one frame (CStateGame_Run.cpp) */
    void OnGameEnd();    /* 0x4c5b90, called by Run */
    bool DrawGame();       /* 0x4c6110: render the frame of the game (CGameStateHandler_Render.cpp) */
    void SetupMapLayers(); /* 0x4c64b0: give GfxEngine the map and the callbacks (CGameStateHandler_Render.cpp) */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c75f0: input and session events (CStateGame_Input.cpp) */
    /* 0x4c5230 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor. The body is the
       original's 0x4c5340 (called as is); operator delete when bit 0 of flags is set. Returns this. (CStateGame_Dtor.cpp) */
    void *DeletingDestructor(uint8_t flags);
    /* 0x4c5340 (thiscall, no argument; ret 0): the destructor body that DeletingDestructor runs (CStateGame_Dtor.cpp). The
       original's EH frame only cleans up while unwinding and is not reproduced; the vtable is stored at the start and the end. */
    void DestructBody();
    /* 0x4c6430 (cdecl, no argument, ret 0; the ecx is not read): releases the GUI objects of the game. The GUI controller (the
       global at 0xA32A30) is unregistered from the event engine and deleted through its slot 1 with flag 1; the GUI engine (0xA32A0C)
       gets its destructor and operator delete; the start screens' GUI set (0x7B875C) gets operator delete. Each pointer is cleared.
       (CStateGame_Dtor.cpp) */
    static void ReleaseGuiObjects();
    /* the two strings (objects at +0x60 and +0x74, the buffer pointer at +4 of each) and the record array that the body
       releases; their members are not named yet */
    msvc6::MsvcString &StringAt60() { return gameType.typeName; }
    msvc6::MsvcString &StringAt74() { return gameType.modeName; }
    void *Records158() { return options.players; } /* 8 records of 0x1C bytes, each starting with a MsvcString */

    /* members used by Run */
    DWORD    &NextFrameTime() { return m_nextFrameTime; }    /* when the next game tick is due */
    DWORD    &RenderTime() { return m_renderTime; }       /* ms the last DrawGame took (CGameStateHandler_Render.cpp) */
    unsigned &RenderHistory() { return m_renderHistory; } /* shift register, bit 31 = rendered */
    int      &Field10() { return m_field10; }
    unsigned &SeedSyncTick() { return m_seedSyncTick; }
    int      &Field18() { return m_field18; }
    uint8_t  &CatchUp() { return m_catchUp; }  /* run up to 840 ticks in one frame */
    uint8_t  &Timed() { return m_timed; }    /* 0: render only, no game ticks */
    uint8_t  &NoTicks() { return m_noTicks; }
    uint8_t  &RightDragScrolling() { return m_rightDragScrolling; } /* 1 while the right button scrolls the view (OnMouseMove, OnRightDown, OnRightUp) */
    int      &Field70() { return gameType.modeIndex; }
    uint8_t  &SendSync() { return gameType.notSinglePlayer; } /* send the random seed and the 0xFA6 value */
    uint8_t  &FrameDrawn() { return gameType.unknown65; } /* set by DrawGame */
    uint8_t  &CheatsActive() { return m_cheatsActive; } /* toggled by the chat line "!incubation2" (game/cheats) */
    uint8_t  &Started() { return m_started; }  /* the first frame has run */
    unsigned &Tick0xDC() { return m_tick0xDC; }
    uint8_t  &SendFA8() { return m_sendFA8; }

    /* the view: the map's size in cells (0x2C, 0x30), the scroll offsets (0x34, 0x38) and the zoom, 16.16
       fixed point between 0xE0000 and 0x480000 (0x3C); the game's rectangle on the screen (0xBC..0xC8) */
    int     &MapW() { return gameType.mapWidth; }
    int     &MapH() { return gameType.mapHeight; }
    int     &ViewX() { return gameType.viewX; }
    int     &ViewY() { return gameType.viewY; }
    int     &Zoom() { return gameType.zoom; }
    /* the scale of ZoomScale (about 1 / 38000; 0x5D8FA8 of the original) */
    static constexpr float kZoomScaleFactor = 0x1.b9611a0000000p-16f;
    static const float &ZoomScaleFactor() { return kZoomScaleFactor; }
    /* 0x4C60E0 (thiscall, no arguments; ret 0; the value is returned in st(0), so a double here): (uint32)(Zoom - 0xE0000) times
       the float of ZoomScaleFactor, computed in double, which holds the original's 80-bit product exactly in this range.
       CSoundManager::CalcVolume adds 20 to it and truncates. */
    double   ZoomScale() { return static_cast<double>(static_cast<uint32_t>(Zoom() - 0xE0000)) * static_cast<double>(ZoomScaleFactor()); }
    int     *ViewRect() { return m_viewRect; } /* left, top, right, bottom */
    void    UpdateView();                   /* 0x4ca8c0: keep the view on the map, hand it to GfxEngine */
    void    CenterOn(int mapX, int mapY);   /* 0x4caa30 (ret 8) */
    /* 0x4caaa0 (thiscall, no argument; ret 0): Timed = 1, the time stamp at +0xD4 = timeGetTime() (the name Begin is a guess),
       then the cursor shape is set to 0 with the cursor shown (IGfxEngine::SetCursorShape(true, 0)). */
    void    Begin();
    DWORD   &StartTime() { return m_startTime; } /* timeGetTime() taken by Begin; its use is not known (guess) */
    void    ZoomUp(int steps);              /* 0x4ca6c0: zoom value up (ret 4), sends event 0x25D */
    void    ZoomDown(int steps);            /* 0x4ca7c0: zoom value down (ret 4), sends event 0x25D */
    void    ZoomAt(int steps, int x, int y); /* zoom (steps > 0: up) with the map point under screen (x, y) kept there */
    void    BorderScroll();                 /* 0x4ca9b0: scroll by the speed while the mouse is at a screen border */
    void    ResetViewRect();                /* 0x4ca9f0: the game's rectangle = the screen right of the 210 pixel panel */
    uint8_t TogglePause();                  /* 0x4c6530: no game ticks and no input; returns the new NoTicks */
    SGameOptions *Options() { return &options; }
    int     &BorderScrollX() { return m_borderScrollX; }
    int     &BorderScrollY() { return m_borderScrollY; }
    void    FillOptions();                  /* 0x4c66f0: the options panels' values from the settings */
    void    ApplyOptions();                 /* 0x4c6ce0: write the panels' values to the settings and save them */
    void    ApplySoundOptions();            /* 0x4c7230: set the sound volumes and the music from the panels' values */
    bool    ClockRunning();                 /* 0x4c73d0: not while the right button scrolls (RightDragScrolling) nor with NoTicks */
    bool    TicksAllowed();                 /* 0x4c7520 (this = *0xA32A04) */
    /* 0x4c7220 (thiscall, one stack argument (ebx at the call in Construct, not read); ret 4; returns false): an empty method that
     * Construct calls and whose result it drops. The name is a guess from the empty body. Defined in CStateGame_Sweep6.cpp. */
    bool    EmptyReturnsFalse(int unused);
    void    SendOrder(int type, unsigned a, unsigned b, int player, int c18, int c1c); /* 0x4c65c0 (ret 0x18) */
    static bool ScreenToMinimap(const int *pt, int *out); /* 0x4c6690 (ret 8) */
    /* the ring of the logic events (+0xB0), built by InitGameRun and deleted with the game */
    CLogicRingBuffer *&LogicRing() { return m_logicRing; }
    void    *Session20() { return &gameType; }       /* object tested by 0x5839F0 */
    int     &ResultTeam() { return gameType.settingsInt38; } /* compared with the local player's team */
    uint8_t &EndRequested() { return m_endRequested; } /* set by HandleEvent on event 0x17 */

    /* mouse input state, written by the handlers of CStateGame_Input.cpp (OnLeftDown, OnLeftUp, OnRightDown, ...).
       The names come from the code that sets and reads each byte (guesses where marked). */
    uint8_t &GuiInputEnabled() { return m_guiInputEnabled; } /* set with IGuiEngine::EnableEventInput by GuiInput */
    uint8_t &LeftButtonDown() { return m_leftButtonDown; }  /* 1 from the left press until its release */
    uint8_t &RightButtonDown() { return m_rightButtonDown; } /* 1 from the right press until its release */
    uint8_t &CentreScrolling() { return m_centreScrolling; } /* both buttons: the cursor is fixed in the screen centre */
    uint8_t &MinimapDragging() { return m_minimapDragging; } /* the press was on the minimap; cleared by the release */
    /* 0x90/0x94 and 0x98/0x9C are reused: the centre scroll (both buttons) writes the left press point into 0x90/0x94
       and drag scrolling overwrites 0x98/0x9C with the cursor position, which OnRightUp restores. */
    int     &MouseX() { return gameType.mouseX; }       /* the cursor position of the last mouse move */
    int     &MouseY() { return gameType.mouseY; }
    int     &LeftPressX() { return m_leftPressX; }   /* the left press point (the centre press in centre scroll) */
    int     &LeftPressY() { return m_leftPressY; }
    int     &RightPressX() { return m_rightPressX; }  /* the right press point; the cursor position once drag scrolling starts */
    int     &RightPressY() { return m_rightPressY; }
    int     &ScrollCentreX() { return m_scrollCentreX; } /* the screen centre the cursor is held at while scrolling */
    int     &ScrollCentreY() { return m_scrollCentreY; }

    /* the object's data; +0x00 is the vptr of CGameState. +0x20..+0x8F is the game's CGameType (clock, view, names) */
    DWORD    m_nextFrameTime;      /* +0x04 */
    DWORD    m_renderTime;         /* +0x08 */
    unsigned m_renderHistory;      /* +0x0C */
    int      m_field10;            /* +0x10 */
    unsigned m_seedSyncTick;       /* +0x14 */
    int      m_field18;            /* +0x18 */
    uint8_t  m_catchUp;            /* +0x1C */
    uint8_t  m_timed;              /* +0x1D */
    uint8_t  m_noTicks;            /* +0x1E */
    uint8_t  m_guiInputEnabled;    /* +0x1F */
    ::game::CGameType gameType;    /* +0x20 */
    int      m_leftPressX;         /* +0x90 */
    int      m_leftPressY;         /* +0x94 */
    int      m_rightPressX;        /* +0x98 */
    int      m_rightPressY;        /* +0x9C */
    int      m_scrollCentreX;      /* +0xA0 */
    int      m_scrollCentreY;      /* +0xA4 */
    uint8_t  m_leftButtonDown;     /* +0xA8 */
    uint8_t  m_rightButtonDown;    /* +0xA9 */
    uint8_t  m_rightDragScrolling; /* +0xAA */
    uint8_t  m_centreScrolling;    /* +0xAB */
    uint8_t  m_minimapDragging;    /* +0xAC */
    uint8_t  m_unknownAD[3];
    CLogicRingBuffer *m_logicRing; /* +0xB0 */
    int      m_borderScrollX;      /* +0xB4: 2 right, other non-zero left */
    int      m_borderScrollY;      /* +0xB8: 4 down, other non-zero up */
    int      m_viewRect[4];        /* +0xBC: left, top, right, bottom */
    int      m_fieldCC;            /* +0xCC */
    int      m_fieldD0;            /* +0xD0 */
    DWORD    m_startTime;          /* +0xD4 */
    uint8_t  m_fieldD8;            /* +0xD8 */
    uint8_t  m_started;            /* +0xD9 */
    uint8_t  m_cheatsActive;       /* +0xDA */
    uint8_t  m_endRequested;       /* +0xDB */
    unsigned m_tick0xDC;           /* +0xDC */
    uint8_t  m_sendFA8;            /* +0xE0 */
    uint8_t  m_unknownE1[3];
    SGameOptions options;          /* +0xE4: its players are the 8 records at +0x158 */
};
static_assert(offsetof(CStateGame, gameType) == 0x20, "CStateGame::gameType");
static_assert(offsetof(CStateGame, m_leftPressX) == 0x90, "CStateGame::m_leftPressX");
static_assert(offsetof(CStateGame, m_logicRing) == 0xB0, "CStateGame::m_logicRing");
static_assert(offsetof(CStateGame, m_borderScrollX) == 0xB4, "CStateGame::m_borderScrollX");
static_assert(offsetof(CStateGame, m_viewRect) == 0xBC, "CStateGame::m_viewRect");
static_assert(offsetof(CStateGame, m_tick0xDC) == 0xDC, "CStateGame::m_tick0xDC");
static_assert(offsetof(CStateGame, options) == 0xE4, "CStateGame::options");
static_assert(offsetof(CStateGame, options) + offsetof(SGameOptions, players) == 0x158, "CStateGame::options.players");
static_assert(sizeof(CStateGame) == 0x238, "CStateGame");
}
/* the CGameType that the running game embeds (the pointer at 0xA32A04 is NULL in the menus) */
inline game::CGameType &game::CGameType::Running() { return game::states::game::CStateGame::Current()->gameType; }
void CC_THISCALL S4R_CStateGame_OnGameEnd(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_Run(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_HandleEvent(::game::states::game::CStateGame *self, const engine::CEvn_Event *ev);
bool CC_THISCALL S4R_CStateGame_DrawGame(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_SetupMapLayers(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_UpdateView(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_CenterOn(::game::states::game::CStateGame *self, int mapX, int mapY);
void CC_THISCALL S4R_CStateGame_ZoomUp(::game::states::game::CStateGame *self, int steps);
void CC_THISCALL S4R_CStateGame_ZoomDown(::game::states::game::CStateGame *self, int steps);
/* 0x4C60E0 (thiscall, no arguments; ret 0; double in st(0)) */
double CC_THISCALL S4R_CStateGame_ZoomScale(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_ResetViewRect(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_BorderScroll(::game::states::game::CStateGame *self);
uint8_t CC_THISCALL S4R_CStateGame_TogglePause(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_TicksAllowed(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_ClockRunning(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_FillOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_ApplyOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_ApplySoundOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_SendOrder(::game::states::game::CStateGame *self, int type, unsigned a, unsigned b, int player, int c18, int c1c);
bool CC_STDCALL S4R_CStateGame_ScreenToMinimap(const int *pt, int *out);
void *CC_THISCALL S4R_CStateGame_DeletingDestructor(::game::states::game::CStateGame *self, uint8_t flags); /* 0x4c5230 (slot 0, ret 4) */
void CC_THISCALL S4R_CStateGame_DestructBody(::game::states::game::CStateGame *self); /* 0x4c5340 (ret 0) */
void CC_THISCALL S4R_CStateGame_Begin(::game::states::game::CStateGame *self); /* 0x4caaa0 (ret 0) */
void CC_CDECL S4R_CStateGame_ReleaseGuiObjects(); /* 0x4c6430 (ret 0) */
::game::states::game::CStateGame *CC_THISCALL S4R_CStateGame_Construct(::game::states::game::CStateGame *self, int unused); /* 0x4c4950 (ret 4) */
bool CC_THISCALL S4R_CStateGame_SetupGui(::game::states::game::CStateGame *self, void *guiSet); /* 0x4c6f10 (ret 4) */
bool CC_THISCALL S4R_CStateGame_EmptyReturnsFalse(::game::states::game::CStateGame *self, int unused); /* 0x4c7220 (ret 4) */
void CC_THISCALL S4R_CStateGame_LoadRaceGuiSet(::game::states::game::CStateGame *self); /* 0x4c6150 (ret 0) */
bool CC_CDECL S4R_CStateGame_InitGameRun(void); /* 0x4e4710 (cdecl, no arguments; bool in al) */

#endif
