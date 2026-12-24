/**
 * @file XmlNode.cpp
 * @brief XmlNode: the base of the XML node classes (guess; see XmlNode.hpp)
 * @details
 *   Functions 0x58F090, 0x58F0B0 and 0x58F110 of S4_Main.exe. The base constructor 0x58EF50 and the other functions listed
 *   in XmlNode.hpp are still original.
 */

#include "io/xml/XmlNode.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the XML node base class */
constexpr uint32_t kXmlNodeVtable = 0x00604CE8u;
} // namespace

/* 0x58F0B0 (thiscall, no arguments; ret 0): vtable = XmlNode; the name is released (ptr, len, res cleared). */
void XmlNode::DestroyBase()
{
    vtable = reinterpret_cast<void *>(kXmlNodeVtable);
    name.ReleaseShared();
}

/* 0x58F110 (thiscall, no arguments; ret 0): push this; ecx = the owner list (+0x14); call 0x590090 (COwnedObjectList::Remove).
 * The original does not test the owner for null; neither does this port. */
void XmlNode::RemoveFromOwner()
{
    ownerList->Remove(this);
}

/* 0x58F090 (thiscall, one stack argument: the flags; ret 4): the base body, then operator delete when bit 0 is set. */
XmlNode *CC_THISCALL S4R_XmlNode_ScalarDeletingDtor(XmlNode *self, uint32_t flags)
{
    self->DestroyBase();
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}

void CC_THISCALL S4R_XmlNode_DestroyBase(XmlNode *self)
{
    self->DestroyBase();
}

void CC_THISCALL S4R_XmlNode_RemoveFromOwner(XmlNode *self)
{
    self->RemoveFromOwner();
}

} // namespace xml
} // namespace io
