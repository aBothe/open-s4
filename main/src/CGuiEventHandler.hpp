/* CGuiEventHandler.hpp - the GUI event handler of S4_Main.exe (RTTI CGuiEventHandler, vtable 0x602040). Rebuilt here: vtable
 * slot 1 (0x55F7F0, the deleting destructor) and vtable slot 2 (0x560930). Slot 0 (0x55F860) and the body 0x55F810 (stores the
 * vtable and clears the fields) stay original. The layout of the object is not decoded here (the body writes up to +0x52). */
#ifndef S4R_CGUIEVENTHANDLER_HPP
#define S4R_CGUIEVENTHANDLER_HPP

#include "msvc6.h"

class CGuiEventHandler {
public:
    /* Vtable slot 1 at 0x55F7F0 (thiscall, one stack argument: flags; ret 4): the deleting destructor. Runs the original body
     * 0x55F810, then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this on both paths. */
    CGuiEventHandler *DeletingDestructor(uint32_t flags);

    /* Vtable slot 2 at 0x560930 (thiscall, no arguments; ret 0): returns 0 and changes nothing. */
    int32_t Slot2();
};

/* the hook entry points (thiscall); the original addresses are in the comments */
CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_DeletingDestructor(CGuiEventHandler *self, uint32_t flags); /* 0x55F7F0 */
int32_t CC_THISCALL S4R_CGuiEventHandler_Slot2(CGuiEventHandler *self);                                       /* 0x560930 */

#endif
