/* addons/IExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IEXTRACD_HPP
#define S4R_IEXTRACD_HPP

#include "msvc6.h"

/* Add-ons ("extra CDs"), CExtraCD.cpp. Layout as in the original (12 bytes). */
namespace addons {
class IExtraCD {
public:
    virtual ~IExtraCD() noexcept(false) {}
    virtual void Reset() = 0;
    virtual bool IsAvailable() = 0;
    virtual void ShowStartScreen(int a, int b) = 0;
    virtual void ShowMainScreen(int a, int b) = 0;
    virtual bool Detect() = 0;

    /* 0x4E3F10 (vtable slot 0 of the original vtable 0x5DC2FC; thiscall, one stack argument; ret 4): stores the vtable,
     * frees the object when bit 0 of flags is set, returns this */
    void *DeletingDestructor(uint8_t flags);

    /* 0x4E3F00 (thiscall, no arguments; ret 0): the constructor body of the interface, which stores its vtable 0x5DC2FC only */
    void SetVtableOnly();
};
}

void *CC_THISCALL S4R_IExtraCD_DeletingDestructor(addons::IExtraCD *self, uint8_t flags); /* 0x4E3F10 */
void CC_THISCALL S4R_IExtraCD_SetVtableOnly(addons::IExtraCD *self); /* 0x4E3F00 */

#endif
