/* game/states/CStateGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEGAME_HPP
#define S4R_CSTATEGAME_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The chat cheats are on: a byte of CStateGame at +0xDA, toggled by the chat line "!incubation2" (CStateGame_Input.cpp). */
#define CSTATEGAME_CHEATS_ACTIVE_OFFSET 0xDA
/* The game result event (0x37): wParam = the winning team. It is the event that ends a game with a win: a victory
   condition sends it, and so does the chat cheat "!win". Per the project notes it is used for nothing else; the
   rebuilt code only reads it in CStateGame::HandleEvent (not checked against every sender in the original). */
#define EVENT_GAME_RESULT 0x37

/* The running game (state factory 0x4C4850, vtable 0x5D8FB0). Still original except the function that
 * ends the game (CStateGame_Run.cpp); the members are reached through their offsets. Never constructed here. */
/* The in-game options as the options panels show them (CStateGame + 0xE4): FillOptions copies the settings
   (GAMESETTINGS.cfg, the globals at 0x7B8xxx) in, ApplyOptions writes the panel's values back. */
namespace game::states::game {
struct SPlayerOption {
    msvc6::MsvcString name;      /* +0x00: the player's name (multibyte) */
    int        color;     /* +0x10 */
    int        kind;      /* +0x14: 2 human, 3 / 4 computer */
    uint8_t    chatOn;    /* +0x18: the player's chat lines are shown (humans) */
    uint8_t    otherTeam; /* +0x19: not in the local player's team */
    uint8_t    pad[2];
};
}
namespace game::states::game {
struct SGameOptions {
    int     f00;              /* +0xE4: 0 */
    int     screenMode;       /* +0xE8: Screenmode */
    int     f08;              /* +0xEC: the value of 0x7B8E74 */
    int     textureQuality;   /* +0xF0 */
    uint8_t c0f4, c0f5;       /* +0xF4: control enable flags */
    uint8_t padF6[2];
    int     landscapeHardware; /* +0xF8 */
    uint8_t c0fc, c0fd;       /* +0xFC */
    uint8_t padFE[2];
    int     objectHardware;   /* +0x100 */
    uint8_t c104, c105;       /* +0x104 */
    uint8_t pad106[2];
    int     filtering;        /* +0x108 */
    uint8_t objectHardwareOn; /* +0x10C */
    uint8_t c10d;             /* +0x10D */
    uint8_t pad10E[2];
    int     f110;             /* +0x110: 1 */
    int     soundFXVolume;    /* +0x114 */
    int     musicVolume;      /* +0x118 */
    int     voiceChatVolume;  /* +0x11C */
    int     voiceChatMicro;   /* +0x120 */
    uint8_t musicEnabled;     /* +0x124 */
    uint8_t soundFXEnabled;   /* +0x125 */
    uint8_t voiceChatEnabled; /* +0x126 */
    uint8_t mp3UserFolder;    /* +0x127 */
    int     f128;             /* +0x128: 2 */
    int     extendedTooltip;  /* +0x12C */
    uint8_t borderScroll;     /* +0x130 */
    uint8_t pad131[3];
    int     scrollStep;       /* +0x134 */
    uint8_t popupAllMsgs;     /* +0x138 */
    uint8_t pad139[3];
    int     f13c;             /* +0x13C: 3 */
    int     msgLevelMask;     /* +0x140 */
    int     msgHistory;       /* +0x144 */
    int     f148;             /* +0x148: 4 */
    int     pad14C;
    int     f150;             /* +0x150: the game settings' +0x58 (the number of players) */
    int     localPlayer0;     /* +0x154: the local player, 0-based */
    SPlayerOption players[8]; /* +0x158: index = player number - 1 */
};
}

namespace game::states::game {
class CStateGame : public CGameState {
public:
    static CStateGame *&Current() { return GAME_VAR(CStateGame *, 0x00A32A04); } /* the pointer at 0xA32A04 (g_pGame, g_pGameClock): NULL in the menus */
    bool Run() override; /* 0x4c54a0: one frame (CStateGame_Run.cpp) */
    void OnGameEnd();    /* 0x4c5b90, called by Run */
    bool DrawGame();       /* 0x4c6110: render the frame of the game (CGameStateHandler_Render.cpp) */
    void SetupMapLayers(); /* 0x4c64b0: give GfxEngine the map and the callbacks (CGameStateHandler_Render.cpp) */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4c75f0: input and session events (CStateGame_Input.cpp) */

    /* members used by Run */
    DWORD    &NextFrameTime() { return *(DWORD *)((char *)this + 0x04); }    /* when the next game tick is due */
    DWORD    &RenderTime() { return *(DWORD *)((char *)this + 0x08); }       /* ms the last DrawGame took (CGameStateHandler_Render.cpp) */
    unsigned &RenderHistory() { return *(unsigned *)((char *)this + 0x0C); } /* shift register, bit 31 = rendered */
    int      &Field10() { return *(int *)((char *)this + 0x10); }
    unsigned &SeedSyncTick() { return *(unsigned *)((char *)this + 0x14); }
    int      &Field18() { return *(int *)((char *)this + 0x18); }
    uint8_t  &CatchUp() { return *((uint8_t *)this + 0x1C); }  /* run up to 840 ticks in one frame */
    uint8_t  &Timed() { return *((uint8_t *)this + 0x1D); }    /* 0: render only, no game ticks */
    uint8_t  &NoTicks() { return *((uint8_t *)this + 0x1E); }
    uint8_t  &ClockHeld() { return *((uint8_t *)this + 0xAA); }  /* nonzero: the game clock is held (guessed name) */  /* 1: timed rendering, but no game ticks */
    int      &Field70() { return *(int *)((char *)this + 0x70); }
    uint8_t  &SendSync() { return *((uint8_t *)this + 0x84); } /* send the random seed and the 0xFA6 value */
    uint8_t  &FrameDrawn() { return *((uint8_t *)this + 0x85); } /* set by DrawGame */
    uint8_t  &Started() { return *((uint8_t *)this + 0xD9); }  /* the first frame has run */
    unsigned &Tick0xDC() { return *(unsigned *)((char *)this + 0xDC); }
    uint8_t  &SendFA8() { return *((uint8_t *)this + 0xE0); }

    /* the view: the map's size in cells (0x2C, 0x30), the scroll offsets (0x34, 0x38) and the zoom, 16.16
       fixed point between 0xE0000 and 0x480000 (0x3C); the game's rectangle on the screen (0xBC..0xC8) */
    int     &MapW() { return *(int *)((char *)this + 0x2C); }
    int     &MapH() { return *(int *)((char *)this + 0x30); }
    int     &ViewX() { return *(int *)((char *)this + 0x34); }
    int     &ViewY() { return *(int *)((char *)this + 0x38); }
    int     &Zoom() { return *(int *)((char *)this + 0x3C); }
    int     *ViewRect() { return (int *)((char *)this + 0xBC); } /* left, top, right, bottom */
    void    UpdateView();                   /* 0x4ca8c0: keep the view on the map, hand it to GfxEngine */
    void    CenterOn(int mapX, int mapY);   /* 0x4caa30 (ret 8) */
    void    ZoomUp(int steps);              /* 0x4ca6c0: zoom value up (ret 4), sends event 0x25D */
    void    ZoomDown(int steps);            /* 0x4ca7c0: zoom value down (ret 4), sends event 0x25D */
    void    BorderScroll();                 /* 0x4ca9b0: scroll by the speed while the mouse is at a screen border */
    void    ResetViewRect();                /* 0x4ca9f0: the game's rectangle = the screen right of the 210 pixel panel */
    uint8_t TogglePause();                  /* 0x4c6530: no game ticks and no input; returns the new NoTicks */
    SGameOptions *Options() { return (SGameOptions *)((char *)this + 0xE4); }
    void    FillOptions();                  /* 0x4c66f0: the options panels' values from the settings */
    void    ApplyOptions();                 /* 0x4c6ce0: write the panels' values to the settings and save them */
    void    ApplySoundOptions();            /* 0x4c7230: set the sound volumes and the music from the panels' values */
    void    CheatCommand(msvc6::MsvcString text);  /* 0x4c70d0 (ret 0x10): the chat line "!win" ends the game for the team */
    bool    ClockRunning();                 /* 0x4c73d0: neither ClockHeld nor NoTicks */
    bool    TicksAllowed();                 /* 0x4c7520 (this = *0xA32A04) */
    void    SendOrder(int type, unsigned a, unsigned b, int player, int c18, int c1c); /* 0x4c65c0 (ret 0x18) */
    static bool ScreenToMinimap(const int *pt, int *out); /* 0x4c6690 (ret 8) */
    void    *Session20() { return (char *)this + 0x20; }       /* object tested by 0x5839F0 */
    int     &ResultTeam() { return *(int *)((char *)this + 0x58); } /* compared with the local player's team */
    uint8_t &EndRequested() { return *((uint8_t *)this + 0xDB); } /* set by HandleEvent on event 0x17 */
};
}
void CC_THISCALL S4R_CStateGame_OnGameEnd(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_Run(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_HandleEvent(::game::states::game::CStateGame *self, const engine::CEvn_Event *ev);
bool CC_THISCALL S4R_CStateGame_DrawGame(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_SetupMapLayers(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_UpdateView(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_CenterOn(::game::states::game::CStateGame *self, int mapX, int mapY);
void CC_THISCALL S4R_CStateGame_ZoomUp(::game::states::game::CStateGame *self, int steps);
void CC_THISCALL S4R_CStateGame_ZoomDown(::game::states::game::CStateGame *self, int steps);
void CC_THISCALL S4R_CStateGame_ResetViewRect(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_BorderScroll(::game::states::game::CStateGame *self);
uint8_t CC_THISCALL S4R_CStateGame_TogglePause(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_TicksAllowed(::game::states::game::CStateGame *self);
bool CC_THISCALL S4R_CStateGame_ClockRunning(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_FillOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_ApplyOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_ApplySoundOptions(::game::states::game::CStateGame *self);
void CC_THISCALL S4R_CStateGame_CheatCommand(::game::states::game::CStateGame *self, msvc6::MsvcString text);
void CC_THISCALL S4R_CStateGame_SendOrder(::game::states::game::CStateGame *self, int type, unsigned a, unsigned b, int player, int c18, int c1c);
bool CC_STDCALL S4R_CStateGame_ScreenToMinimap(const int *pt, int *out);

#endif
