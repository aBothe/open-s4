/* addons/CMissionCD2.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD2_HPP
#define S4R_CMISSIONCD2_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"

/* CMissionCD2.cpp */

namespace addons {
class CMissionCD2 : public CExtraCD {   /* Extra3: Mission CD 2 ("Die Neue Welt") */
public:
    /* the IExtraCD pointer variable of this add-on (0x007B8B54), reference: the game assigns it */
    static IExtraCD *&Current() { return GAME_VAR(IExtraCD *, 0x007B8B54); }
    void ShowStartScreen(int a, int b) override; /* 0x4e45a0 */
    bool Detect() override;                      /* 0x4e4550 */
};
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD2(); /* 0x4e3d70 */
bool CC_THISCALL S4R_MissionCD2_Detect(addons::CMissionCD2 *self);
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(addons::CMissionCD2 *self, int a, int b);
/* 0x4e3dc0 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD2 */
void *CC_THISCALL S4R_MissionCD2_DeletingDestructor(addons::CMissionCD2 *self, uint8_t flags);

#endif
