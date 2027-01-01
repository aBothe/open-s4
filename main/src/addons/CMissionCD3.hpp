/* addons/CMissionCD3.hpp - part of the address map of S4_Main.exe, see s4.h */
#pragma once

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"
#include "engine/GuiDialog.hpp"

/* CMissionCD3.cpp */

namespace addons {
class CMissionCD3 final : public CExtraCD {   /* Extra4: Mission CD 3 */
public:
    /* the object of this add-on, null before it is made */
    static IExtraCD *Current() { return current; }
    /* makes the object */
    static IExtraCD *Create();
    void ShowStartScreen(engine::GuiDialog a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CMissionCD3) == 12, "CMissionCD3 layout");
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD3(); /* 0x4e3df0 */
bool CC_THISCALL S4R_MissionCD3_Detect(addons::CMissionCD3 *self);
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(addons::CMissionCD3 *self, engine::GuiDialog a, int b);
/* 0x4e3e40 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD3 */
void *CC_THISCALL S4R_MissionCD3_DeletingDestructor(addons::CMissionCD3 *self, uint8_t flags);
