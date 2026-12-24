/**
 * @file XmlComment.cpp
 * @brief XmlComment: the comment node of the XML reader (guess; see XmlComment.hpp)
 * @details
 *   Function 0x592B50 of S4_Main.exe (slot 3 of vtable 0x604DAC).
 */

#include "io/xml/XmlComment.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a comment (COMMENT_NODE) */
constexpr uint32_t kXmlCommentKind = 8u;
} // namespace

/* 0x592B50 (slot 3): kind == 8. The original returns al; the other path returns the false of 0x58F100. */
bool XmlComment::IsKind(uint32_t kind)
{
    return kind == kXmlCommentKind;
}

/* 0x58E700 (thiscall, no arguments; ret 0): value released (count byte, operator delete at 0 or 0xFF; then cleared), and the
 * base part 0x58F0B0 (XmlNode::DestroyBase) runs last, so the vtable ends as XmlNode's. The derived vtable is not written here. */
void XmlComment::DestroyBody()
{
    value.ReleaseShared();
    DestroyBase();
}

bool CC_THISCALL S4R_XmlComment_IsKind(XmlComment *self, uint32_t kind)
{
    (void)self;
    return XmlComment::IsKind(kind);
}

/* 0x5927A0 (thiscall, one stack argument: the flags; ret 4; this in eax): the derived body, then operator delete when bit 0 of
 * the flags is set. */
XmlComment *CC_THISCALL S4R_XmlComment_ScalarDeletingDtor(XmlComment *self, uint32_t flags)
{
    self->DestroyBody();
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}

void CC_THISCALL S4R_XmlComment_DestroyBody(XmlComment *self)
{
    self->DestroyBody();
}

} // namespace xml
} // namespace io
