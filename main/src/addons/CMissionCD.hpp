/* addons/CMissionCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#pragma once

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"
#include "engine/GuiDialog.hpp"

/* CMissionCD.cpp */

namespace addons {
class CMissionCD final : public CExtraCD {   /* Extra1: Mission CD */
public:
    /* the object of this add-on, null before it is made */
    static IExtraCD *Current() { return current; }
    /* makes the object */
    static IExtraCD *Create();
    void ShowStartScreen(engine::GuiDialog a, int b) override; /* 0x4e4480 */
    bool Detect() override;                      /* 0x4e4430 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CMissionCD) == 12, "CMissionCD layout");
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD(); /* 0x4e3c70 */
bool CC_THISCALL S4R_MissionCD_Detect(addons::CMissionCD *self);
void CC_THISCALL S4R_MissionCD_ShowStartScreen(addons::CMissionCD *self, engine::GuiDialog a, int b);
/* 0x4e3cc0 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD */
void *CC_THISCALL S4R_MissionCD_DeletingDestructor(addons::CMissionCD *self, uint8_t flags);
/* 0x4e3f30 (CExtraCD::Reset, slot 1 of the add-ons; thiscall, no argument; ret 0): the base's function, hooked from here */
void CC_THISCALL S4R_MissionCD_ExtraCDReset(addons::CExtraCD *self);
