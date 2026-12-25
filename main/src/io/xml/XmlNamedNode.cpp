/**
 * @file XmlNamedNode.cpp
 * @brief XmlNamedNode: the XmlNode subclass of vtable 0x604D48 (guess; see XmlNamedNode.hpp)
 * @details
 *   Functions 0x590740 (constructor) and 0x590760 (scalar deleting destructor) of S4_Main.exe.
 */

#include "io/xml/XmlNamedNode.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable the constructor writes over the base's 0x604CE8 */
constexpr uintptr_t kXmlNamedNodeVtable = 0x00604D48u;
/* the flag bit of a scalar deleting destructor that frees the object */
constexpr uint32_t kDeleteFlag = 1u;
} // namespace

/* 0x590740 (thiscall, owner and source; ret 8; returns this): the XmlNode constructor, then the vtable */
XmlNamedNode *XmlNamedNode::Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    XmlNode::Construct(owner, source);
    vtable = reinterpret_cast<void *>(kXmlNamedNodeVtable);
    return this;
}

/* 0x590760 (thiscall, the flags; ret 4; returns this): the body is XmlNode::DestroyBase (0x590780 jumps to 0x58F0B0) */
XmlNamedNode *XmlNamedNode::ScalarDeletingDtor(uint32_t flags)
{
    DestroyBase();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

XmlNamedNode *CC_THISCALL S4R_XmlNamedNode_Construct(XmlNamedNode *self, game::COwnedObjectList *owner,
                                                     const msvc6::MsvcString *source)
{
    XmlNamedNode *const result = self->Construct(owner, source);
    S4R_NO_TAIL_JUMP();
    return result;
}

XmlNamedNode *CC_THISCALL S4R_XmlNamedNode_ScalarDeletingDtor(XmlNamedNode *self, uint32_t flags)
{
    XmlNamedNode *const result = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
