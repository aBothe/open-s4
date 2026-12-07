/* addons/CMissionCD2.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD2_HPP
#define S4R_CMISSIONCD2_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"

/* CMissionCD2.cpp */

namespace addons {
class CMissionCD2 : public CExtraCD {   /* Extra3: Mission CD 2 ("Die Neue Welt") */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e45a0 */
    bool Detect() override;                      /* 0x4e4550 */
};
}

IExtraCD *CC_CDECL S4R_NewMissionCD2(); /* 0x4e3d70 */
bool CC_THISCALL S4R_MissionCD2_Detect(CMissionCD2 *self);
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(CMissionCD2 *self, int a, int b);

#endif
