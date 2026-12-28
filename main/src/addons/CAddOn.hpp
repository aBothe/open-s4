/* addons/CAddOn.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CADDON_HPP
#define S4R_CADDON_HPP

#include "msvc6.h"
#include "addons/CExtraCD.hpp"
#include "addons/IExtraCD.hpp"
#include "WrapperTrace.hpp"

/* CAddOn.cpp */

namespace addons {
class CAddOn : public CExtraCD {   /* Extra2: Add-On (Trojans) */
public:
    /* the object of this add-on, null before it is made. On 2.50.1508 original code may have stored it, through a
       factory that is not hooked: then it is read from the old slot. */
    static IExtraCD *Current() { return current != nullptr ? current : GAME_VAR(IExtraCD *, EXE_ADDRESS(0x007B8B50)); }
    /* makes the object. Its pointer is also stored at 0x7B8B50, where the original stored it: functions of the exe that are
       not rebuilt (0x53DDA0, and more on 2.50.1508) read it there. */
    static IExtraCD *Create();
    /* vtable slot 2 (IsAvailable: CExtraCD::IsAvailable, 0x4E43D0, the same body as the other add-on classes). Current() holds
       only the object of the factory S4R_NewCAddOn (0x4E3CF0 resp. 0x4E3D70 in the original stores this class's vtable), so the
       call is direct. The vtable route stays for S4REBUILD_SKIP. */
    static bool CallIsAvailable()
    {
        S4R_COUNT_WRAPPER(CAddOn_IsAvailable);
        if (S4R_WRAPPER_VIRTUAL(CAddOn_IsAvailable))
            return reinterpret_cast<bool (CC_THISCALL *)(void *)>(VFUNC(Current(), 2))(Current());
        return static_cast<CAddOn *>(Current())->CExtraCD::IsAvailable();
    }
    void ShowStartScreen(int a, int b) override; /* 0x4e4520 */
    bool Detect() override;                      /* 0x4e44d0 */

private:
    static inline IExtraCD *current = nullptr;
};

static_assert(sizeof(CAddOn) == 12, "CAddOn layout");
}

addons::IExtraCD *CC_CDECL S4R_NewAddOn(); /* 0x4e3cf0 */
bool CC_THISCALL S4R_AddOn_Detect(addons::CAddOn *self);
void CC_THISCALL S4R_AddOn_ShowStartScreen(addons::CAddOn *self, int a, int b);
/* 0x4e3d40 (vtable slot 0; thiscall, one stack argument; ret 4): the scalar deleting destructor of CAddOn */
void *CC_THISCALL S4R_AddOn_DeletingDestructor(addons::CAddOn *self, uint8_t flags);

#endif
