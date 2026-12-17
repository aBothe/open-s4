/* game/CLogic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CLOGIC_HPP
#define S4R_CLOGIC_HPP

#include "msvc6.h"

/* CLogic.cpp: CLogic, the object at *0xA32A28 (its other members are original) */
namespace game::simulation {
class CLogic {
public:
    static CLogic *&Current() { return GAME_VAR(CLogic *, 0x00A32A28); } /* the pointer at 0xA32A28 */
    void Update();             /* 0x4b2860: the logic step of a tick */
    void SpreadLevels();       /* 0x4b2de0 */
    void UpdateCursor();       /* 0x4b2a20 */
    void UpdateAmbientSound(); /* 0x4b2d00 */
    /* 0x4B2730 (thiscall, no argument; ret 0): the destructor body. It sets the vtable 0x5D77C8, runs the destructors of nine
     * static objects, releases the objects at +0x20 (vtable slot 2) and +0x24 (slot 3), and sets the base vtable 0x5D6FE0.
     * The original's exception frame (fs:[0] and the state word) is not reproduced. */
    void DtorBody();
};
}
void CC_THISCALL S4R_CLogic_Update(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_SpreadLevels(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateCursor(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateAmbientSound(game::simulation::CLogic *self);
void CC_THISCALL S4R_CLogic_DtorBody(game::simulation::CLogic *self); /* 0x4B2730 */

#endif
