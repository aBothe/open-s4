/* addons/CMissionCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD_HPP
#define S4R_CMISSIONCD_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"

/* CMissionCD.cpp */

namespace addons {
class CMissionCD : public CExtraCD {   /* Extra1: Mission CD */
public:
    /* the IExtraCD pointer variable of this add-on (0x007B8B4C), reference: the game assigns it */
    static IExtraCD *&Current() { return GAME_VAR(IExtraCD *, 0x007B8B4C); }
    void ShowStartScreen(int a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */
};
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD(); /* 0x4e3c70 */
bool CC_THISCALL S4R_MissionCD_Detect(addons::CMissionCD *self);
void CC_THISCALL S4R_MissionCD_ShowStartScreen(addons::CMissionCD *self, int a, int b);

#endif
