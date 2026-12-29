/* game/states/campaigns/CStateMDRandomMapParameters.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP
#define S4R_CSTATEMDRANDOMMAPPARAMETERS_HPP

#include "game/MineralResourceLevel.hpp"
#include "game/LobbyScreenState.hpp"
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "game/states/CGameState.hpp"
#include "game/StartResourceLevel.hpp"

/* The random map parameters screen of the Single Player map settings (vtable 0x5DA114 in the original, RTTI
 * CStateMDRandomMapParameters). The factory 0x4DAB20 (cdecl, one int) allocates the object (12 bytes, 0xC) and runs the
 * constructor 0x4DAB80 (flag = the factory's int: 0 opens dialog 7, otherwise dialog 6). The dialog is opened by Open
 * (0x4DBC70) on g_currentDialog with the procedure 0x548070 (S4R_CStateMDRandomMapParameters_DialogProcedure). */
namespace game::states::addons {
class CStateMDRandomMapParameters final : public CGameState {
public:
    /* the "Neue Welt" check box of the random map screen and its label, shown when Mission CD 2 is available */
    static constexpr int kNewWorldCheckbox      = 0x7E9;
    static constexpr int kNewWorldCheckboxLabel = 0x7EA;

    /* the random map state block at 0x7B8860 (0xB8 bytes): written by the constructor, read by the dialog and the map
       preview. The names come from the values that the screen shows; the others are not named yet. */
    struct State {
        uint32_t size;        /* +0x00: 0xB8, the size of the block (set by the constructor) */
        uint32_t seed;        /* +0x04: the "Random Number" of the screen: (rand() * 32767 + rand()) % 1000000 */
        uint32_t mapSize;     /* +0x08: 512, the "Map Size" of the screen (512x512) */
        uint32_t landMass;    /* +0x0C: 70, the "Land Mass" in percent */
        ::game::MineralResourceLevel mineralResources; /* +0x10: the "Mineral Resources" setting */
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
    /* 0x548070 (cdecl, three stack arguments: message, wParam, lParam; plain ret; returns al): the dialog procedure of the
       screen (CStateMDRandomMapParameters_Dialog.cpp) */
    static bool CC_CDECL DialogProcedure(int32_t message, int32_t wParam, int32_t lParam);
    static CGameState *CC_CDECL Create(int param);           /* 0x4dab20 */
    /* the map preview: DrawPreview locks the owner image of the screen (control 0x7E6), renders the map image into it and
       unlocks it; RenderPreview draws the map (w x h, the source image is 16 bit) and the players' icons into dst (pitch in
       bytes). Both are cdecl without arguments (DrawPreview) and five arguments (RenderPreview, ret 0). */
    static void CC_CDECL DrawPreview();                      /* 0x4dbc90 */
    static void CC_CDECL RenderPreview(const uint16_t *src, uint16_t *dst, unsigned pitch, int w, int h); /* 0x4dbd20 */

    /* the state block (see State) and the game name string of the screen (0x7B772C, a std::wstring of the Map Settings:
       "Player's game" by default, written by the constructor) */
    static State &Block() { static State value{}; return value; }
    static msvc6::MsvcWString &GameName() { return ::game::LobbyScreenState::Instance().gameName; }

    /* the settings of the screen (its arrows and buttons; the constructor sets the defaults). The constructor and the
       HandleEvent share them; the names come from their use. */
    static int &Players() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().players); }        /* the players (2 .. 8): settings +0x58 and +0x300; 2 by default */
    static int &Teams() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().teams); }          /* the teams (2 .. 8, not more than the players): settings +0x30; 2 by default */
    static ::game::StartResourceLevel &StartResources() { return ::game::LobbyScreenState::Instance().startResourceLevel; } /* the starter goods (Few .. Many): settings +0x28; Medium by default */
    static int &Cycle() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().cycle); }          /* the cycle value (1 .. 5): settings +0x30C; 1 by default */
    static int &Unnamed7710() { return reinterpret_cast<int &>(::game::LobbyScreenState::Instance().unnamed7710); }    /* 0 (set by the constructor); not named yet */
    static uint8_t &CycleA() { return ::game::LobbyScreenState::Instance().cycleA; } /* set by the cycle (1 with values 1 and 3, 0 with value 5 and flag 0); 1 by default */
    static uint8_t &CycleB() { return ::game::LobbyScreenState::Instance().cycleB; } /* set by the cycle (1 with value 1, 0 with value 3); 1 by default */
    static uint8_t &ButtonFlags() { return ::game::LobbyScreenState::Instance().buttonFlags; } /* bit 0: the 0x4B button; settings +0x218 */
    static uint8_t &ButtonFlagB() { return ::game::LobbyScreenState::Instance().buttonFlagB; } /* the 0x4C button; settings +0x4B1 */
    static uint8_t &NetErrorShown() { static uint8_t value{}; return value; } /* 1 while the network error box is shown (set by 0x1B6B) */

    /* the render clock of Run (original globals, owned by this class): the flag byte (bit 0: the last render time is set)
       and the time of the last frame (timeGetTime) */
    static uint8_t &RenderFlags() { static uint8_t value{}; return value; }
    static DWORD &LastRender() { static DWORD value{}; return value; }

    uint8_t m_flag;       /* +0x04: the flag of the factory (the constructor's argument, a byte) */
    uint8_t m_unknown5[7]; /* +0x05: not set by the constructor */
};
static_assert(sizeof(CStateMDRandomMapParameters) == 0xC, "the factory allocates 0xC bytes for the object");
static_assert(sizeof(CStateMDRandomMapParameters::State) == 0xB8, "the state block at 0x7B8860 is 0xB8 bytes");
}

/* hook entry points: qualified calls with `this` in ECX (the state's own members, not virtual dispatch) */
::game::states::addons::CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_ctor(
    ::game::states::addons::CStateMDRandomMapParameters *self, int flag);
bool CC_THISCALL S4R_CStateMDRandomMapParameters_Run(::game::states::addons::CStateMDRandomMapParameters *self);
::game::states::addons::CStateMDRandomMapParameters *CC_THISCALL S4R_CStateMDRandomMapParameters_DeletingDtor(
    ::game::states::addons::CStateMDRandomMapParameters *self, int flags);
void CC_THISCALL S4R_CStateMDRandomMapParameters_dtor(::game::states::addons::CStateMDRandomMapParameters *self);
void CC_THISCALL S4R_CStateMDRandomMapParameters_Open(::game::states::addons::CStateMDRandomMapParameters *self);
bool CC_THISCALL S4R_CStateMDRandomMapParameters_HandleEvent(::game::states::addons::CStateMDRandomMapParameters *self,
                                                              const engine::CEvn_Event *ev); /* 0x4daf60 */
/* hook entry of 0x548070 (cdecl, three stack arguments; plain ret) */
bool CC_CDECL S4R_CStateMDRandomMapParameters_DialogProcedure(int32_t message, int32_t wParam, int32_t lParam);

#endif
