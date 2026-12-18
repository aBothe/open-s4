/* game/CTutorial.hpp - the tutorial object (RTTI ".?AVCTutorial@@", vtable 0x005D7FBC). It is the fixed global object at 0x007B3F98;
 * only its base-part vptr store is rebuilt here. */
#ifndef S4R_CTUTORIAL_HPP
#define S4R_CTUTORIAL_HPP

#include "msvc6.h"

class CTutorial {
public:
    static const uint32_t kVtable = 0x005D7FBC; /* stored at +0x00 of the object */
    static const uint32_t kInstance = 0x007B3F98; /* the global object */

    /* 0x004BBE20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
};

/* hook thunk of CTutorial::SetVtableOnly (0x004BBE20) */
void CC_CDECL S4R_CTutorial_SetVtableOnly();

#endif
