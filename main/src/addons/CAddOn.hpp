/* addons/CAddOn.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CADDON_HPP
#define S4R_CADDON_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"

/* CAddOn.cpp */

namespace addons {
class CAddOn : public CExtraCD {   /* Extra2: Add-On (Trojans) */
public:
    /* the IExtraCD pointer variable of this add-on (0x007B8B50), reference: the game assigns it */
    static IExtraCD *&Current() { return GAME_VAR(IExtraCD *, 0x007B8B50); }
    void ShowStartScreen(int a, int b) override; /* 0x4e4520 */
    bool Detect() override;                      /* 0x4e44d0 */
};
}

addons::IExtraCD *CC_CDECL S4R_NewAddOn(); /* 0x4e3cf0 */
bool CC_THISCALL S4R_AddOn_Detect(addons::CAddOn *self);
void CC_THISCALL S4R_AddOn_ShowStartScreen(addons::CAddOn *self, int a, int b);
/* 0x4e3d40 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CAddOn */
void *CC_THISCALL S4R_AddOn_DeletingDestructor(addons::CAddOn *self, uint8_t flags);

#endif
