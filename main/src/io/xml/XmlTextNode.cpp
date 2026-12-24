/**
 * @file XmlTextNode.cpp
 * @brief XmlTextNode: the text node of the XML reader (guess; see XmlTextNode.hpp)
 * @details
 *   Functions 0x58F240 and 0x58F260 of S4_Main.exe. The constructors 0x58F120 and 0x58F2B0 and the factory 0x58F660 are still
 *   original (see XmlNode.hpp).
 */

#include "io/xml/XmlTextNode.hpp"

namespace io {
namespace xml {

/* 0x58F260 (thiscall, no arguments; ret 0): value released (count byte, operator delete at 0 or 0xFF; then cleared),
 * and the base part 0x58F0B0 (XmlNode::DestroyBase) runs last, so the vtable ends as XmlNode's. */
void XmlTextNode::DestroyBody()
{
    value.ReleaseShared();
    DestroyBase();
}

/* 0x58F240 (thiscall, one stack argument: the flags; ret 4; this in eax): the derived body, then operator delete when bit 0
 * of the flags is set. */
XmlTextNode *CC_THISCALL S4R_XmlTextNode_ScalarDeletingDtor(XmlTextNode *self, uint32_t flags)
{
    self->DestroyBody();
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}

void CC_THISCALL S4R_XmlTextNode_DestroyBody(XmlTextNode *self)
{
    self->DestroyBody();
}

/* 0x58F3C0 and 0x58F500 (thiscall, one stack argument: the hidden result; ret 4): the allocator byte of the value is copied,
 * the result starts empty and takes the value's text (assign(value, 0, npos), the library's copy). */
msvc6::MsvcString *XmlTextNode::CopyValue(msvc6::MsvcString *out) const
{
    out->allocator = value.allocator;
    out->ptr = 0;
    out->len = 0;
    out->res = 0;
    out->Assign(value);
    return out;
}

/* 0x58F640 (thiscall, one stack argument: the type; ret 4): the DOM TEXT_NODE type (3) answers true; other types answer false. */
bool XmlTextNode::IsNodeType(uint32_t type) const
{
    return type == 3;
}

msvc6::MsvcString *CC_THISCALL S4R_XmlTextNode_CopyValue(XmlTextNode *self, msvc6::MsvcString *out)
{
    msvc6::MsvcString *result = self->CopyValue(out);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_XmlTextNode_IsNodeType(XmlTextNode *self, uint32_t type)
{
    bool result = self->IsNodeType(type);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
