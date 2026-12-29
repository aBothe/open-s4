/* addons/IExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IEXTRACD_HPP
#define S4R_IEXTRACD_HPP

#include "msvc6.h"

/* Add-ons ("extra CDs"), CExtraCD.cpp. The interface of RTTI IExtraCD (vtable 0x5DC2FC): slot 0 is the destructor, slots 1 to 5
 * are pure here. The implementation is CExtraCD (addons/CExtraCD.cpp). */
namespace addons {
class IExtraCD {
public:
    virtual ~IExtraCD() noexcept(false) {}
    virtual void Reset() = 0;
    virtual bool IsAvailable() = 0;
    virtual void ShowStartScreen(int a, int b) = 0;
    virtual void ShowMainScreen(int a, int b) = 0;
    virtual bool Detect() = 0;
};
}

#endif
