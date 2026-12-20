/* game/states/campaigns/CStateMDRandomMapParameters.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP
#define S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The random map parameters screen of the Single Player map settings (vtable 0x5DA114 in the original, RTTI
 * CStateMDRandomMapParameters). The factory 0x4DAB20 (cdecl, one int) allocates the object (12 bytes, 0xC) and runs the
 * constructor 0x4DAB80 (flag = the factory's int: 0 opens dialog 7, otherwise dialog 6). The dialog is opened by Open
 * (0x4DBC70) on g_currentDialog with the procedure 0x548070 (not rebuilt yet). */
namespace game::states::addons {
class CStateMDRandomMapParameters : public CGameState {
public:
    /* the random map state block at 0x7B8860 (0xB8 bytes): written by the constructor, read by the dialog and the map
       preview. The names come from the values that the screen shows; the others are not named yet. */
    struct State {
        uint32_t size;        /* +0x00: 0xB8, the size of the block (set by the constructor) */
        uint32_t seed;        /* +0x04: the "Random Number" of the screen: (rand() * 32767 + rand()) % 1000000 */
        uint32_t mapSize;     /* +0x08: 512, the "Map Size" of the screen (512x512) */
        uint32_t landMass;    /* +0x0C: 70, the "Land Mass" in percent */
        uint32_t unk10;       /* +0x10: 10 (the value is not named yet) */
        uint32_t unk14;       /* +0x14: 0 */
        uint32_t unk18;       /* +0x18: 0 */
        uint32_t unk1C;       /* +0x1C: 0 */
        uint32_t unk20;       /* +0x20: 2 */
        uint8_t  unk24;       /* +0x24: 0 */
        uint8_t  pad25[3];    /* +0x25: padding */
        struct Entry {        /* 0x10 bytes each, nine of them from +0x28 */
            uint32_t size;    /* +0x00: 0x10 (set by the constructor) */
            int32_t  value;   /* +0x04: -1 */
            uint32_t unk8;    /* +0x08: 0 */
            uint32_t unkC;    /* +0x0C: 0 */
        } entries[9];
    };

    explicit CStateMDRandomMapParameters(int flag);          /* 0x4dab80 */
    ~CStateMDRandomMapParameters() override;                 /* 0x4daf10 (the deleting dtor 0x4daef0 is the thunk below) */
    bool Run() override;                                     /* 0x4dbc00: a frame at most every 30 ms */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4daf60: the message handler (CStateMDRandomMapParameters_Event.cpp) */
    void Open();                                             /* 0x4dbc70: OpenDialog(g_currentDialog, 0x548070) */
    static CGameState *CC_CDECL Create(int param);           /* 0x4dab20 */
    /* the map preview: DrawPreview locks the owner image of the screen (control 0x7E6), renders the map image into it and
       unlocks it; RenderPreview draws the map (w x h, the source image is 16 bit) and the players' icons into dst (pitch in
       bytes). Both are cdecl without arguments (DrawPreview) and five arguments (RenderPreview, ret 0). */
    static void CC_CDECL DrawPreview();                      /* 0x4dbc90 */
    /* 0x4D3160 (cdecl, no arguments; ret 0; eax result): the AI level of the map generation, the global at 0x7B8DF8 (which the other
       campaign states read too; the owner is this screen because its generation reads the level through this getter). */
    static int CC_CDECL AILevel();
    static void CC_CDECL RenderPreview(const uint16_t *src, uint16_t *dst, unsigned pitch, int w, int h); /* 0x4dbd20 */

    /* the state block (see State) and the game name string of the screen (0x7B772C, a std::wstring of the Map Settings:
       "Player's game" by default, written by the constructor) */
    static State &Block() { return GAME_VAR(State, 0x007B8860); }
    static msvc6::MsvcWString &GameName() { return GAME_VAR(msvc6::MsvcWString, 0x007B772C); }

    /* the render clock of Run (original globals, owned by this class): the flag byte (bit 0: the last render time is set)
       and the time of the last frame (timeGetTime) */
    static uint8_t &RenderFlags() { return GAME_VAR(uint8_t, 0x007B8859); }
    static DWORD &LastRender() { return GAME_VAR(DWORD, 0x007B885C); }

    uint8_t m_flag;       /* +0x04: the flag of the factory (the constructor's argument, a byte) */
    uint8_t m_unknown5[7]; /* +0x05: not set by the constructor */
};
static_assert(sizeof(CStateMDRandomMapParameters) == 0xC, "the factory allocates 0xC bytes for the object");
static_assert(sizeof(CStateMDRandomMapParameters::State) == 0xB8, "the state block at 0x7B8860 is 0xB8 bytes");
}

/* hook entry points: qualified calls with `this` in ECX (the state's own members, not virtual dispatch) */
::game::states::addons::CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_ctor(
    ::game::states::addons::CStateMDRandomMapParameters *self, int flag);
int CC_CDECL S4R_CStateMDRandomMapParameters_AILevel(); /* 0x4D3160 */
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(::game::states::addons::CStateMDRandomMapParameters *self);
::game::states::addons::CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(
    ::game::states::addons::CStateMDRandomMapParameters *self, int flags);
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(::game::states::addons::CStateMDRandomMapParameters *self);
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(::game::states::addons::CStateMDRandomMapParameters *self);
bool CC_THISCALL S4R_CStateMDRandomMapParameters_HandleEvent(::game::states::addons::CStateMDRandomMapParameters *self,
                                                              const engine::CEvn_Event *ev); /* 0x4daf60 */

#endif
