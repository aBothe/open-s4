/*
 * IFSNode.cpp - the scalar deleting destructor of io::IFSNode (RTTI ".?AVIFSNode@@", vtable 0x5C1B48)
 */
#include "s4.h"
#include "StoreVtable.hpp"
#include "io/IFSNode.hpp"

namespace io {

/* 0x403AE0 (virtual slot 6; thiscall, one argument: the flags; ret 4; returns this): mov [esi], 0x5C1B48; then operator delete
 * (0x5AFEF6, cdecl) on this when bit 0 of the flags is set */
IFSNode *IFSNode::ScalarDeleting(uint8_t flags)
{
    StoreVtable(this, VTBL_IFSNode);
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

} /* namespace io */

io::IFSNode *CC_THISCALL S4R_IFSNode_ScalarDeleting(io::IFSNode *self, uint8_t flags)
{
    io::IFSNode *const result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
