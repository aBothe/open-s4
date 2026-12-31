/* io/IFSNode.hpp - the file system node interface (RTTI ".?AVIFSNode@@", vtable 0x5C1B48), the base of io::CFile */
#ifndef S4R_IFSNODE_HPP
#define S4R_IFSNODE_HPP

#include "msvc6.h"

namespace io {

/* The base part of io::CFile: a vptr at +0 and nothing else. Slots 0 to 2 are the bodies CFile uses (0x403AA0 returns 0,
 * 0x403AB0 returns 0, 0x403AC0 does nothing); slots 3 to 5 are pure in the original (purecall); slot 6 is the destructor.
 * Slot 5 has no caller; it keeps the destructor in slot 6, where the
 * map editor's own code expects it.
 * The names of slots 3 and 4 are the ones CFile gives them. The class name is the original's RTTI name. */
class IFSNode {
public:
    /* 0x403AA0 (virtual slot 0; one argument; ret 4): returns 0 */
    virtual int32_t ReturnZeroSlot0(int32_t unused);
    /* 0x403AB0 (virtual slot 1; one argument; ret 4): returns 0 */
    virtual int32_t ReturnZeroSlot1(int32_t unused);
    /* 0x403AC0 (virtual slot 2; one argument; ret 4): does nothing */
    virtual void NoOpSlot2(int32_t unused);
    /* virtual slot 3 (pure here): the address of the name */
    virtual msvc6::MsvcString *ReturnNameAddress() = 0;
    /* virtual slot 4 (pure here): the size of the file */
    virtual long GetSize() = 0;
    /* 0x403B10 (virtual slot 5; one argument; ret 4): calls slot 2 of the other node with this one */
    virtual void PassToSlot2(IFSNode *other);
    /* virtual slot 6: the destructor. The scalar deleting destructor of the original (0x403AE0) is the compiler's. */
    virtual ~IFSNode();
};

static_assert(sizeof(IFSNode) == 4, "io::IFSNode is the vptr only");

} /* namespace io */

/* hook thunk of the destructor; the thunks of slots 0 to 2 are declared with io::CFile in CFile.hpp */
/* 0x403AE0 (virtual slot 6 of the IFSNode vtable; thiscall, one argument: the flags; ret 4; returns this): the scalar deleting
 * destructor: the destructor, then operator delete when bit 0 of the flags is set */
io::IFSNode *CC_THISCALL S4R_IFSNode_ScalarDeleting(io::IFSNode *self, uint8_t flags);

#endif
