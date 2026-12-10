/* game/states/CGameState.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CGAMESTATE_HPP
#define S4R_CGAMESTATE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* Game states (CGameState, vtable 0x5D816C in the original): created by a factory
 * function stored in the state list, run once per main-loop tick, receive the menu commands. */
namespace game::states {
class CGameState {
public:
    virtual ~CGameState() {}
    virtual bool Run() { return false; }                                   /* 0x4bca10 */
    virtual bool HandleEvent(const engine::CEvn_Event *ev) { (void)ev; return false; } /* 0x4bca20 */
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

#endif
