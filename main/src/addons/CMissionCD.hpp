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
    /* the object of this add-on, null before it is made. On 2.50.1508 original code may have stored it, through a
       factory that is not hooked: then it is read from the old slot. */
    static IExtraCD *Current() { return current != nullptr ? current : GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B4C)); }
    /* makes the object. Its pointer is also stored at 0x7B8B4C, where the original stored it: functions of the exe that are
       not rebuilt (0x53DDA0, and more on 2.50.1508) read it there. */
    static IExtraCD *Create();
    void ShowStartScreen(int a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CMissionCD) == 12, "CMissionCD layout");
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD(); /* 0x4e3c70 */
bool CC_THISCALL S4R_MissionCD_Detect(addons::CMissionCD *self);
void CC_THISCALL S4R_MissionCD_ShowStartScreen(addons::CMissionCD *self, int a, int b);
/* 0x4e3cc0 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD */
void *CC_THISCALL S4R_MissionCD_DeletingDestructor(addons::CMissionCD *self, uint8_t flags);
/* 0x4e3f30 (CExtraCD::Reset, slot 1 of the add-ons; thiscall, no argument; ret 0): the base's function, hooked from here */
void CC_THISCALL S4R_MissionCD_ExtraCDReset(addons::CExtraCD *self);

#endif
