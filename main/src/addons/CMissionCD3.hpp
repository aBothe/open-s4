/* addons/CMissionCD3.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD3_HPP
#define S4R_CMISSIONCD3_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"

/* CMissionCD3.cpp */

namespace addons {
class CMissionCD3 : public CExtraCD {   /* Extra4: Mission CD 3 */
public:
    /* the IExtraCD pointer variable of this add-on (0x007B8B58), reference: the game assigns it */
    static IExtraCD *&Current() { return GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B58)); }
    void ShowStartScreen(int a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */
};
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD3(); /* 0x4e3df0 */
bool CC_THISCALL S4R_MissionCD3_Detect(addons::CMissionCD3 *self);
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(addons::CMissionCD3 *self, int a, int b);
/* 0x4e3e40 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD3 */
void *CC_THISCALL S4R_MissionCD3_DeletingDestructor(addons::CMissionCD3 *self, uint8_t flags);

#endif
