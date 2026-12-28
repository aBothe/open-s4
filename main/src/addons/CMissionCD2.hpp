/* addons/CMissionCD2.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMISSIONCD2_HPP
#define S4R_CMISSIONCD2_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"
#include "WrapperTrace.hpp"

/* CMissionCD2.cpp */

namespace addons {
class CMissionCD2 : public CExtraCD {   /* Extra3: Mission CD 2 ("Die Neue Welt") */
public:
    /* the object of this add-on, null before it is made. On 2.50.1508 original code may have stored it, through a
       factory that is not hooked: then it is read from the old slot. */
    static IExtraCD *Current() { return current != nullptr ? current : GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B54)); }
    /* makes the object. Its pointer is also stored at 0x7B8B54, where the original stored it: functions of the exe that are
       not rebuilt (0x53DDA0, and more on 2.50.1508) read it there. */
    static IExtraCD *Create();
    /* vtable slot 2 (IsAvailable: CExtraCD::IsAvailable, 0x4E43D0, the same body as the other add-on classes). Current() holds
       only the object of the factory S4R_NewCMissionCD2 (0x4E3CF0 resp. 0x4E3D70 in the original stores this class's vtable), so the
       call is direct. The vtable route stays for S4REBUILD_SKIP. */
    static bool CallIsAvailable()
    {
        S4R_COUNT_WRAPPER(CMissionCD2_IsAvailable);
        if (S4R_WRAPPER_VIRTUAL(CMissionCD2_IsAvailable))
            return reinterpret_cast<bool (CC_THISCALL *)(void *)>(VFUNC(Current(), 2))(Current());
        return static_cast<CMissionCD2 *>(Current())->CExtraCD::IsAvailable();
    }
    void ShowStartScreen(int a, int b) override; /* 0x4e45a0 */
    bool Detect() override;                      /* 0x4e4550 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CMissionCD2) == 12, "CMissionCD2 layout");
}

addons::IExtraCD *CC_CDECL S4R_NewMissionCD2(); /* 0x4e3d70 */
bool CC_THISCALL S4R_MissionCD2_Detect(addons::CMissionCD2 *self);
void CC_THISCALL S4R_MissionCD2_ShowStartScreen(addons::CMissionCD2 *self, int a, int b);
/* 0x4e3dc0 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CMissionCD2 */
void *CC_THISCALL S4R_MissionCD2_DeletingDestructor(addons::CMissionCD2 *self, uint8_t flags);

#endif
