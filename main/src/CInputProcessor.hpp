/* CInputProcessor.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * CInputProcessor (RTTI vtable 0x5D75FC, final vtable 0x5D7608 after the body). Its deleting destructor is 0x4A99D0; the body
 * (0x4AA5F0) is EH-framed in the original but does plain work: it stores the vtable, clears the list owned at +8 (see
 * ClearQueue), frees the blocks at +0x58 and +4, and zeroes +8, +0x58, +0x5C and +0x60.
 *
 * Only the members the body touches are described. The rest of the layout is not needed here.
 */
#ifndef S4R_CINPUTPROCESSOR_HPP
#define S4R_CINPUTPROCESSOR_HPP

#include "msvc6.h"

class CInputProcessor {
public:
    /* 0x4AA5F0 (thiscall, no stack argument; ret): stores the vtable, releases the owned blocks, then stores the final
     * vtable 0x5D7608 and frees the block at +4. */
    void DtorBody();

    /* 0x59B8B0 (thiscall, no stack argument; ret): empties the circular list at q+0x10 (node: next at +0, prev at +4;
     * count at q+0x14), frees the block at q+4, then frees the sentinel. The owner class of this object (the one at +8) is
     * not named yet. */
    static void ClearQueue(void *q);

    /* 0x4A99D0 (vtable slot 0 of 0x5D75FC; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
    /* 0x4AA680 (thiscall, no stack argument; ret): stores 84 dwords into the block at +4 (vtable pointers of the parts
     * of the block, each at its offset), in the order of the disassembly. */
    void SetBlockVtables();
};

void CC_THISCALL S4R_CInputProcessor_DtorBody(CInputProcessor *self);                       /* 0x4AA5F0 */
void *CC_THISCALL S4R_CInputProcessor_DeletingDestructor(CInputProcessor *self, uint8_t flags); /* 0x4A99D0 */
void CC_THISCALL S4R_CInputProcessor_SetBlockVtables(CInputProcessor *self); /* 0x4AA680 */

#endif
