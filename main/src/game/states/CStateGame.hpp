/* game/states/CStateGame.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEGAME_HPP
#define S4R_CSTATEGAME_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The running game (state factory 0x4C4850, vtable 0x5D8FB0). Still original except the function that
 * ends the game (ingame.cpp); the members are reached through their offsets. Never constructed here. */
class CStateGame : public CGameState {
public:
    bool Run() override; /* 0x4c54a0: one frame (ingame.cpp) */
    void OnGameEnd();    /* 0x4c5b90, called by Run */
    bool DrawGame();       /* 0x4c6110: render the frame of the game (render.cpp) */
    void SetupMapLayers(); /* 0x4c64b0: give GfxEngine the map and the callbacks (render.cpp) */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4c75f0: input and session events (gameinput.cpp) */

    /* members used by Run */
    DWORD    &NextFrameTime() { return *(DWORD *)((char *)this + 0x04); }    /* when the next game tick is due */
    DWORD    &RenderTime() { return *(DWORD *)((char *)this + 0x08); }       /* ms the last DrawGame took (render.cpp) */
    unsigned &RenderHistory() { return *(unsigned *)((char *)this + 0x0C); } /* shift register, bit 31 = rendered */
    int      &Field10() { return *(int *)((char *)this + 0x10); }
    unsigned &SeedSyncTick() { return *(unsigned *)((char *)this + 0x14); }
    int      &Field18() { return *(int *)((char *)this + 0x18); }
    uint8_t  &CatchUp() { return *((uint8_t *)this + 0x1C); }  /* run up to 840 ticks in one frame */
    uint8_t  &Timed() { return *((uint8_t *)this + 0x1D); }    /* 0: render only, no game ticks */
    uint8_t  &NoTicks() { return *((uint8_t *)this + 0x1E); }  /* 1: timed rendering, but no game ticks */
    int      &Field70() { return *(int *)((char *)this + 0x70); }
    uint8_t  &SendSync() { return *((uint8_t *)this + 0x84); } /* send the random seed and the 0xFA6 value */
    uint8_t  &FrameDrawn() { return *((uint8_t *)this + 0x85); } /* set by DrawGame */
    uint8_t  &Started() { return *((uint8_t *)this + 0xD9); }  /* the first frame has run */
    unsigned &Tick0xDC() { return *(unsigned *)((char *)this + 0xDC); }
    uint8_t  &SendFA8() { return *((uint8_t *)this + 0xE0); }

    void    *Session20() { return (char *)this + 0x20; }       /* object tested by 0x5839F0 */
    int     &ResultTeam() { return *(int *)((char *)this + 0x58); } /* compared with the local player's team */
    uint8_t &EndRequested() { return *((uint8_t *)this + 0xDB); } /* set by HandleEvent on event 0x17 */
};
void CC_THISCALL S4R_CStateGame_OnGameEnd(CStateGame *self);
bool CC_THISCALL S4R_CStateGame_Run(CStateGame *self);
bool CC_THISCALL S4R_CStateGame_HandleEvent(CStateGame *self, const CEvn_Event *ev);
bool CC_THISCALL S4R_CStateGame_DrawGame(CStateGame *self);
void CC_THISCALL S4R_CStateGame_SetupMapLayers(CStateGame *self);

#endif
