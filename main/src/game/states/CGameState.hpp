/* game/states/CGameState.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATE_HPP
#define S4R_CGAMESTATE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* Game states (CGameState, vtable 0x5D816C in the original): created by a factory
 * function stored in the state list, run once per main-loop tick, receive the menu commands. */
namespace game::states::lobby {
class CStateLobbyGameSettings;
class CStateLobbyConnect;
}

namespace game::states {
class CGameState {
public:
    /* the running state (the pointer at 0x7B93D4) */
    static CGameState *&Current() { static CGameState *value{}; return value; } /* 0x7B93D4 */
    virtual ~CGameState() noexcept(false) {} /* an exception passes through destructors, as in the original */
    virtual bool Run() { return false; }                                   /* 0x4bca10 */
    virtual bool HandleEvent(const engine::CEvn_Event *ev) { (void)ev; return false; } /* 0x4bca20 */
    /* the lobby screens (the original cast the running state with RTTI): null unless the state is that screen */
    virtual lobby::CStateLobbyGameSettings *AsLobbyGameSettings() { return nullptr; }
    virtual lobby::CStateLobbyConnect *AsLobbyConnect() { return nullptr; }
    /* 0x4BCA30 (thiscall, one argument: the flags; ret 4; vtable slot 0): the scalar deleting destructor of the base state.
     * Stores the vtable 0x5D816C, then frees the object when bit 0 of the flags is set. Returns this. */
    CGameState *ScalarDtor(uint32_t flags);
};
}

/* hook entry points on the original members of a state class C (qualified calls, no virtual dispatch) */
#define S4R_STATE_HOOKS(C)                                                     \
    C   *CC_THISCALL S4R_##C##_ctor(C *self, int param);                       \
    C   *CC_THISCALL S4R_##C##_DeletingDtor(C *self, int flags);               \
    void CC_THISCALL S4R_##C##_dtor(C *self);                                  \
    bool CC_THISCALL S4R_##C##_Run(C *self);                                   \
    bool CC_THISCALL S4R_##C##_HandleEvent(C *self, const engine::CEvn_Event *ev);     \
    void CC_THISCALL S4R_##C##_Open(C *self);

/* their definitions, in the .cpp file of the state */
#define S4R_STATE_THUNKS(C)                                                                     \
    C *CC_THISCALL S4R_##C##_ctor(C *self, int param) { return new (self) C(param); }           \
    void CC_THISCALL S4R_##C##_dtor(C *self) { self->C::~C(); }                                 \
    C *CC_THISCALL S4R_##C##_DeletingDtor(C *self, int flags)                                   \
    {                                                                                           \
        self->C::~C();                                                                          \
        if (flags & 1)                                                                          \
            operator delete(self);                                                              \
        return self;                                                                            \
    }                                                                                           \
    bool CC_THISCALL S4R_##C##_Run(C *self) { return self->C::Run(); }                          \
    bool CC_THISCALL S4R_##C##_HandleEvent(C *self, const engine::CEvn_Event *ev) { return self->C::HandleEvent(ev); } \
    void CC_THISCALL S4R_##C##_Open(C *self) { self->C::Open(); }

/* hook entry for the base virtual CGameState::Run (0x4BCA10, slot 1; thiscall, no arguments) */
bool CC_THISCALL S4R_CGameState_Run(game::states::CGameState *self);
/* hook entry for the base virtual CGameState::HandleEvent (0x4BCA20, slot 2; thiscall, one argument, ret 4) */
bool CC_THISCALL S4R_CGameState_HandleEvent(game::states::CGameState *self, const engine::CEvn_Event *ev);
/* hook entry for the base deleting destructor CGameState::ScalarDtor (0x4BCA30, slot 0; thiscall, one argument, ret 4) */
game::states::CGameState *CC_THISCALL S4R_CGameState_ScalarDtor(game::states::CGameState *self, uint32_t flags);

#endif
