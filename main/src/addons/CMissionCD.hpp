/* addons/CMissionCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD_HPP
#define S4R_CMISSIONCD_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"

/* CMissionCD.cpp */

namespace addons {
class CMissionCD : public CExtraCD {   /* Extra1: Mission CD */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */
};
}

IExtraCD *CC_CDECL S4R_NewMissionCD(); /* 0x4e3c70 */
bool CC_THISCALL S4R_MissionCD_Detect(CMissionCD *self);
void CC_THISCALL S4R_MissionCD_ShowStartScreen(CMissionCD *self, int a, int b);

#endif
