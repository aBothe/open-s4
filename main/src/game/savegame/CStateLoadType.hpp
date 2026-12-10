/* game/savegame/CStateLoadType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOADTYPE_HPP
#define S4R_CSTATELOADTYPE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"

/* "Load Game": the choice of the kind of save game (dialog 5), CStateLoadGame.cpp; 4 bytes, vtable 0x5D9290 */
namespace game::states::menus {
class CStateLoadType : public ::game::states::CGameState {
public:
    explicit CStateLoadType(int param);            /* 0x4cb990 */
    ~CStateLoadType() override;                    /* 0x4cba20 (deleting: 0x4cba00) */
    bool Run() override;                           /* 0x4cbd00 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4cba70 */
    void Open();                                   /* 0x4cbd70 */
    static ::game::states::CGameState *CC_CDECL Create(int param); /* 0x4cb930 */
};
}

/* the hook entry points of S4R_STATE_HOOKS (game/states/CGameState.hpp), written out here: the macro takes the
   class name unqualified, and this class lives in ::game::savegame */
::game::states::menus::CStateLoadType *CC_THISCALL S4R_CStateLoadType_ctor(::game::states::menus::CStateLoadType *self, int param);
::game::states::menus::CStateLoadType *CC_THISCALL S4R_CStateLoadType_DeletingDtor(::game::states::menus::CStateLoadType *self, int flags);
void CC_THISCALL S4R_CStateLoadType_dtor(::game::states::menus::CStateLoadType *self);
bool CC_THISCALL S4R_CStateLoadType_Run(::game::states::menus::CStateLoadType *self);
bool CC_THISCALL S4R_CStateLoadType_HandleEvent(::game::states::menus::CStateLoadType *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateLoadType_Open(::game::states::menus::CStateLoadType *self);

#endif
