/* IEventHandler.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * IEventHandler (vtable 0x5D7608, the base vtable that CInputProcessor stores last). Its deleting destructor is 0x4A99A0:
 * it stores the vtable, frees the block at +4 (without a null test) and frees the object when bit 0 of the flags is set.
 */
#ifndef S4R_IEVENTHANDLER_HPP
#define S4R_IEVENTHANDLER_HPP

#include "msvc6.h"

class IEventHandler {
public:
    /* 0x4A99A0 (vtable slot 0 of 0x5D7608; thiscall, one stack argument; ret 4): stores the vtable, frees the block at +4,
     * then frees the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};

void *CC_THISCALL S4R_IEventHandler_DeletingDestructor(IEventHandler *self, uint8_t flags); /* 0x4A99A0 */

#endif
