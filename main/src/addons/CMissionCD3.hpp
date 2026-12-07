/* addons/CMissionCD3.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD3_HPP
#define S4R_CMISSIONCD3_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"

/* CMissionCD3.cpp */

namespace addons {
class CMissionCD3 : public CExtraCD {   /* Extra4: Mission CD 3 */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */
};
}

IExtraCD *CC_CDECL S4R_NewMissionCD3(); /* 0x4e3df0 */
bool CC_THISCALL S4R_MissionCD3_Detect(CMissionCD3 *self);
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(CMissionCD3 *self, int a, int b);

#endif
