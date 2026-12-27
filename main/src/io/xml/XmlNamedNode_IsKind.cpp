/**
 * @file XmlNamedNode_IsKind.cpp
 * @brief XmlNamedNode::IsKind (0x590790): slot 3 of vtable 0x604D48 and of the vtables that inherit it (see XmlNamedNode.hpp)
 * @details
 *   Function 0x590790 of S4_Main.exe (thiscall, one stack argument: the node kind; ret 4; bool in al):
 *     if (kind == 5) return true;  else return 0x58F100(kind)   (0x58F100 is stdcall and returns false)
 *   The result is therefore kind == 5, the DOM ENTITY_REFERENCE_NODE type.
 */

#include "io/xml/XmlNamedNode.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of an entity reference (ENTITY_REFERENCE_NODE) */
constexpr uint32_t kEntityReferenceNodeKind = 5u;
} // namespace

/* 0x590790 (slot 3; thiscall, one stack argument: the kind; ret 4; bool in al) */
bool XmlNamedNode::IsKind(uint32_t kind)
{
    return kind == kEntityReferenceNodeKind;
}

bool CC_THISCALL S4R_XmlNamedNode_IsKind(XmlNamedNode *self, uint32_t kind)
{
    (void)self;
    const bool result = XmlNamedNode::IsKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
