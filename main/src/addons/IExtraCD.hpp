/* addons/IExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#pragma once
#include "engine/GuiDialog.hpp"


/* Add-ons ("extra CDs"), CExtraCD.cpp. The interface of RTTI IExtraCD (vtable 0x5DC2FC): slot 0 is the destructor, slots 1 to 5
 * are pure here. The implementation is CExtraCD (addons/CExtraCD.cpp). */
namespace addons {
class IExtraCD {
public:
    virtual ~IExtraCD() noexcept(false) {}
    virtual void Reset() = 0;
    virtual bool IsAvailable() = 0;
    virtual void ShowStartScreen(engine::GuiDialog a, int b) = 0;
    virtual void ShowMainScreen(engine::GuiDialog a, int b) = 0;
    virtual bool Detect() = 0;
};
}
