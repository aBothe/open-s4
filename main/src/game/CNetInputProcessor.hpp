/* game/CNetInputProcessor.hpp - the network input processor (RTTI ".?AVCNetInputProcessor@@", vtable 0x005D7B6C).
 * It is the fixed global object at 0x00795920; only its base-part vptr store is rebuilt here. */
#ifndef S4R_CNETINPUTPROCESSOR_HPP
#define S4R_CNETINPUTPROCESSOR_HPP

#include "msvc6.h"

class CNetInputProcessor {
public:
    static const uint32_t kVtable = 0x005D7B6C; /* stored at +0x00 of the object */
    static const uint32_t kInstance = 0x00795920; /* the global object */

    /* 0x4B87D0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
};

/* hook thunk of CNetInputProcessor::SetVtableOnly (0x4B87D0) */
void CC_CDECL S4R_CNetInputProcessor_SetVtableOnly();

#endif
