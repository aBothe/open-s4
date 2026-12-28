/* addons/CMissionCD3.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD3_HPP
#define S4R_CMISSIONCD3_HPP

#include "engine/ExeImage.hpp"
#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"

/* CMissionCD3.cpp */

namespace addons {
class CMissionCD3 : public CExtraCD {   /* Extra4: Mission CD 3 */
public:
    /* the object of this add-on, null before it is made. 2.50.1508 has no Mission CD 3, and the slot of the table there
       is that of Mission CD 2: it is not read. */
    static IExtraCD *Current()
    {
        if (current != nullptr || engine::RunningExeBuild() != engine::ExeBuild::Reference)
            return current;
        return GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B58));
    }
    /* makes the object. Its pointer is also stored at 0x7B8B58, where the original stored it: functions of the exe that are
       not rebuilt (0x53DDA0, and more on 2.50.1508) read it there. */
    static IExtraCD *Create();
    void ShowStartScreen(int a, int b) override; /* 0x4e4640 */
    bool Detect() override;                      /* 0x4e45f0 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CMissionCD3) == 12, "CMissionCD3 layout");
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD3(); /* 0x4e3df0 */
bool CC_THISCALL S4R_MissionCD3_Detect(addons::CMissionCD3 *self);
void CC_THISCALL S4R_MissionCD3_ShowStartScreen(addons::CMissionCD3 *self, int a, int b);
/* 0x4e3e40 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD3 */
void *CC_THISCALL S4R_MissionCD3_DeletingDestructor(addons::CMissionCD3 *self, uint8_t flags);

#endif
