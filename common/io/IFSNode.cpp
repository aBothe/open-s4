/*
 * IFSNode.cpp - io::IFSNode (RTTI ".?AVIFSNode@@", vtable 0x5C1B48): the base of io::CFile
 */
#include "msvc6_heap.h"
#include "io/IFSNode.hpp"
#include "io/CFile.hpp"

namespace io {

/* 0x403AA0 (virtual slot 0; one argument; ret 4): returns 0 */
int32_t IFSNode::ReturnZeroSlot0(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x403AB0 (virtual slot 1; one argument; ret 4): returns 0 */
int32_t IFSNode::ReturnZeroSlot1(int32_t unused)
{
    (void)unused;
    return 0;
}

/* 0x403AC0 (virtual slot 2; one argument; ret 4): does nothing */
void IFSNode::NoOpSlot2(int32_t unused)
{
    (void)unused;
}

/* 0x403B10 (virtual slot 5) */
void IFSNode::PassToSlot2(IFSNode *other)
{
    other->NoOpSlot2(static_cast<int32_t>(reinterpret_cast<uintptr_t>(this)));
}

/* the destructor has no body of its own: io::CFile's destructor closes the file and releases its names */
IFSNode::~IFSNode()
{
}

} /* namespace io */

int32_t CC_THISCALL S4R_CFile_ReturnZeroSlot0(io::CFile *self, int32_t unused)
{
    const int32_t result = self->IFSNode::ReturnZeroSlot0(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CFile_ReturnZeroSlot1(io::CFile *self, int32_t unused)
{
    const int32_t result = self->IFSNode::ReturnZeroSlot1(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CFile_NoOpSlot2(io::CFile *self, int32_t unused)
{
    self->IFSNode::NoOpSlot2(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x403AE0 (virtual slot 6 of the IFSNode vtable; thiscall, one argument: the flags; ret 4; returns this): the destructor, then
 * operator delete when bit 0 of the flags is set */
io::IFSNode *CC_THISCALL S4R_IFSNode_ScalarDeleting(io::IFSNode *self, uint8_t flags)
{
    self->IFSNode::~IFSNode();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
