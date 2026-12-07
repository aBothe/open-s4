/* game/CLogic.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CLOGIC_HPP
#define S4R_CLOGIC_HPP

#include "msvc6.h"

/* CLogic.cpp: CLogic, the object at *0xA32A28 (its other members are original) */
namespace game {
class CLogic {
public:
    void Update();             /* 0x4b2860: the logic step of a tick */
    void SpreadLevels();       /* 0x4b2de0 */
    void UpdateCursor();       /* 0x4b2a20 */
    void UpdateAmbientSound(); /* 0x4b2d00 */
};
}
void CC_THISCALL S4R_CLogic_Update(CLogic *self);
void CC_THISCALL S4R_CLogic_SpreadLevels(CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateCursor(CLogic *self);
void CC_THISCALL S4R_CLogic_UpdateAmbientSound(CLogic *self);

#endif
