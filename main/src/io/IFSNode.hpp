/* io/IFSNode.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IFSNODE_HPP
#define S4R_IFSNODE_HPP

#include "msvc6.h"

/* IFSNode (RTTI ".?AVIFSNode@@", vtable 0x5C1B48, the same vtable as the IFile base part of io::CFile). Only the vptr at +0 is
 * known: the size and the other members are not in the code rebuilt so far. */
namespace io {
struct IFSNode {
    const void *vptr; /* +0x00 */

    /* 0x403AE0 (virtual slot 6; thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. It stores
       the vptr 0x5C1B48, then deletes the object (operator delete 0x5AFEF6) when bit 0 of the flags is set */
    IFSNode *ScalarDeleting(uint8_t flags);
};
}

#define VTBL_IFSNode ((const void *)EXE_ADDRESS(0x005C1B48))

/* hook thunk of the member above */
io::IFSNode *CC_THISCALL S4R_IFSNode_ScalarDeleting(io::IFSNode *self, uint8_t flags); /* 0x403AE0 */

#endif
