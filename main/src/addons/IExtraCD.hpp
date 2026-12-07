/* addons/IExtraCD.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IEXTRACD_HPP
#define S4R_IEXTRACD_HPP

#include "msvc6.h"

/* Add-ons ("extra CDs"), CExtraCD.cpp. Layout as in the original (12 bytes). */
namespace addons {
class IExtraCD {
public:
    virtual ~IExtraCD() {}
    virtual void Reset() = 0;
    virtual bool IsAvailable() = 0;
    virtual void ShowStartScreen(int a, int b) = 0;
    virtual void ShowMainScreen(int a, int b) = 0;
    virtual bool Detect() = 0;
};
}

#endif
