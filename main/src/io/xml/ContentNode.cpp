/**
 * @file ContentNode.cpp
 * @brief ContentNode: a content node read by the element content loop (see ContentNode.hpp)
 * @details
 *   Function 0x58D140 of S4_Main.exe (cdecl: the reader, the value; ret; the node in eax). The node comes from 0x58D1D0
 *   (cdecl: the reader, the address of the flag byte, the value). The flag byte starts at 0; the callee may set it.
 */

#include "io/xml/ContentNode.hpp"
#include "io/xml/ContentText.hpp"
#include "io/xml/OwnedNodePtr.hpp"

namespace io {
namespace xml {

namespace {

/* 0x58D1D0 (cdecl: the reader, the flag byte, the value; returns the node or null in eax) */
typedef void *(CC_CDECL *ContentNodeFn)(TextLineReader *, uint8_t *, void *);

constexpr uintptr_t kContentNodeAddr = 0x0058D1D0u;

} // namespace

void *ContentNode::ReadContentNode(TextLineReader *reader, void *value)
{
    uint8_t flag = 0;
    OwnedNodePtr node;
    node.Set(reinterpret_cast<ContentNodeFn>(kContentNodeAddr)(reader, &flag, value));
    if (node.node == nullptr) {
        return nullptr;
    }
    /* the node is read through when the flag is clear; a throw leaves the node owned, so it is deleted */
    if (flag == 0) {
        ContentText::ReadContentText(node.node, reader);
    }
    /* the normal path hands the node back to the caller (no delete) */
    node.Release();
    return node.node;
}

void *CC_CDECL S4R_ContentNode_ReadContentNode(TextLineReader *reader, void *value)
{
    void *const result = ContentNode::ReadContentNode(reader, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
