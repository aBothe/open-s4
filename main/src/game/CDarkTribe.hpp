/* game/CDarkTribe.hpp - the dark tribe object (RTTI ".?AVCDarkTribe@@", vtable 0x005D69E0). It is the fixed global object at 0x0077986C;
 * only its base-part vptr store is rebuilt here. */
#ifndef S4R_CDARKTRIBE_HPP
#define S4R_CDARKTRIBE_HPP

#include "msvc6.h"

class CDarkTribe {
public:
    static const uint32_t kVtable = 0x005D69E0; /* stored at +0x00 of the object */
    static const uint32_t kInstance = 0x0077986C; /* the global object */

    /* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
};

/* hook thunk of CDarkTribe::SetVtableOnly (0x0048FB20) */
void CC_CDECL S4R_CDarkTribe_SetVtableOnly();

#endif
