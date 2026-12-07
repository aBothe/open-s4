/* addons/CAddOn.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CADDON_HPP
#define S4R_CADDON_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"

/* CAddOn.cpp */

namespace addons {
class CAddOn : public CExtraCD {   /* Extra2: Add-On (Trojans) */
public:
    void ShowStartScreen(int a, int b) override; /* 0x4e4520 */
    bool Detect() override;                      /* 0x4e44d0 */
};
}

IExtraCD *CC_CDECL S4R_NewAddOn(); /* 0x4e3cf0 */
bool CC_THISCALL S4R_AddOn_Detect(CAddOn *self);
void CC_THISCALL S4R_AddOn_ShowStartScreen(CAddOn *self, int a, int b);

#endif
