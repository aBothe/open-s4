/* game/states/lobby/CStateLobbyGameSettings.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOBBYGAMESETTINGS_HPP
#define S4R_CSTATELOBBYGAMESETTINGS_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* The network game settings screen (STATE_NETGAME, factory 0x4CD040): vtable 0x5D9460 (slot 0 deleting dtor 0x4CD630,
 * slot 1 Run 0x4CE330, slot 2 HandleEvent 0x4CE550, slot 3 0x4CDB60 (ret 4), slot 4 0x4D0EF0 (ret 8)). The ctor 0x4CD0A0
 * (ret 4, SEH prologue) and the body 0x4CD690 (SEH prologue: sets the vtable, closes the dialog at +0x8050, the apply of
 * the settings; not decoded further) are the original code.
 *
 * Rebuilt here: the factory 0x4CD040, Run 0x4CE330 and the deleting dtor 0x4CD630. Still original: the ctor, the body,
 * HandleEvent 0x4CE550 and slots 3 and 4. The fields below are the ones Run and the dtor use. */
namespace game::states::lobby {
class CStateLobbyGameSettings : public ::game::states::CGameState {
public:
    static constexpr int GS_DIRTY_COUNT = 8; /* the flag bytes at +0x8054..+0x805B (Run loops over them) */

    static ::game::states::CGameState *CC_CDECL Create(int unused); /* 0x4cd040 */
    bool Run() override;                     /* 0x4ce330 */

    /* the rest of the object is not named: +0x004..+0x8053 is the original's (the settings, the fields of the body) */
    uint8_t m_bulk[0x4];                     /* +0x004..+0x007 */
    uint8_t m_bulk2[0x8048];                 /* +0x008..+0x804F */
    int     m_dialog;                        /* +0x8050: the dialog the body closes (CloseDialog in 0x4CD690) */
    uint8_t m_dirty[GS_DIRTY_COUNT];         /* +0x8054: one flag per changed setting, cleared by Run */
};
static_assert(sizeof(::game::states::CGameState) == 4, "CGameState is the vtable pointer only");
static_assert(sizeof(CStateLobbyGameSettings) == 0x805C, "CStateLobbyGameSettings is 0x805C bytes (factory 0x4CD040)");
/* offsets without offsetof (the class is polymorphic): the base, then the blocks in order */
static_assert(sizeof(::game::states::CGameState) + sizeof(CStateLobbyGameSettings::m_bulk) + sizeof(CStateLobbyGameSettings::m_bulk2) == 0x8050, "m_dialog at 0x8050");
static_assert(0x8050 + sizeof(CStateLobbyGameSettings::m_dialog) == 0x8054, "m_dirty at 0x8054");
}

/* hook entry points (original addresses in the comments); the thiscall ones take the state in ECX */
bool CC_THISCALL S4R_CStateLobbyGameSettings_Run(::game::states::lobby::CStateLobbyGameSettings *self); /* 0x4ce330 */
::game::states::lobby::CStateLobbyGameSettings *CC_THISCALL S4R_CStateLobbyGameSettings_DeletingDtor(::game::states::lobby::CStateLobbyGameSettings *self, int flags); /* 0x4cd630 */

#endif
