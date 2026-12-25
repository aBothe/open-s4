/**
 * @file XmlRootElement.cpp
 * @brief XmlRootElement: the root element of a document in the XML reader (see XmlRootElement.hpp)
 * @details
 *   Function 0x58B0A0 of S4_Main.exe. Original code (thiscall, the owner in ecx, one argument: the reader; ret 4):
 *     node = ContentNode::ReadContentNode(reader, owner)   (0x58D140, cdecl; the owner is the value argument)
 *     if node == 0: RaiseError(0x10) on the reader          (0x58AA20; never returns)
 *     owner->+0x50 = node
 *     owner list push(owner, node)                          (0x58F8A0, thiscall; the owner in ecx)
 */

#include "io/xml/XmlRootElement.hpp"
#include "io/xml/ContentNode.hpp"

namespace io {
namespace xml {

namespace {

/* the owner's field that keeps the root node (+0x50; the owner's class is not known) */
constexpr uintptr_t kRootNodeOffset = 0x50u;

/* 0x58F8A0 (the owner list's push): thiscall, the list in ecx, one stack argument (the node); ret 4. Called by address. */
using PushNodeFn = void(CC_THISCALL *)(void *, void *);
constexpr uintptr_t kOwnerListPushAddr = 0x0058F8A0u;

} // namespace

void XmlRootElement::ReadRoot(void *owner, TextLineReader *reader)
{
    void *const node = ContentNode::ReadContentNode(reader, owner);
    if (node == nullptr) {
        /* error 0x10: the reader throws, so the code below is not reached */
        reader->RaiseError(0x10);
    }

    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(owner) + kRootNodeOffset) = node;
    reinterpret_cast<PushNodeFn>(kOwnerListPushAddr)(owner, node);
}

void CC_THISCALL S4R_XmlRootElement_ReadRoot(void *owner, TextLineReader *reader)
{
    XmlRootElement::ReadRoot(owner, reader);
    S4R_NO_TAIL_JUMP();
}

} // namespace xml
} // namespace io
