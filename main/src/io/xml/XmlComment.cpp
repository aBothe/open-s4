/**
 * @file XmlComment.cpp
 * @brief XmlComment: the comment node of the XML reader (guess; see XmlComment.hpp)
 * @details
 *   Function 0x592B50 of S4_Main.exe (slot 3 of vtable 0x604DAC).
 */

#include "io/xml/XmlComment.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a comment (COMMENT_NODE) */
constexpr uint32_t kXmlCommentKind = 8u;
/* the vtable of the comment node */
constexpr uint32_t kXmlCommentVtable = 0x00604DACu;
/* the name of the node, built in a temporary string by the original */
constexpr char kXmlCommentName[] = "#comment";
} // namespace

/* 0x5927C0 (thiscall, two stack arguments: the owner list, the value; ret 8; returns this). The original, in order:
 *   temp = "#comment"; XmlNode base constructor(owner, temp); release temp;
 *   value.allocator = source.allocator; value.ptr = 0; len = 0; res = 0; value.assign(source, 0, npos);
 *   vtable = 0x604DAC. A throw in the assign destroys the base part (XmlNode::DestroyBase). */
void XmlComment::ConstructComment(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    msvc6::MsvcString name;
    name.Init(kXmlCommentName);
    msvc6::UnwindGuard releaseName([&] { name.ReleaseShared(); });
    XmlNode::Construct(owner, &name);
    releaseName.Dismiss();
    name.ReleaseShared();

    msvc6::UnwindGuard destroyBase([&] { DestroyBase(); });
    value.allocator = source->allocator;
    value.ptr = nullptr;
    value.len = 0;
    value.res = 0;
    value.Assign(*source);
    destroyBase.Dismiss();
    vtable = reinterpret_cast<void *>(kXmlCommentVtable);
}

/* 0x592680 (thiscall, one stack argument: the value; ret 4; returns this): the same as 0x5927C0, with the owner list of the
 * global 0x00A32A60 (XmlNode::DefaultOwnerList). */
void XmlComment::ConstructCommentWithDefaultOwner(const msvc6::MsvcString *source)
{
    ConstructComment(XmlNode::DefaultOwnerList(), source);
}

XmlComment *CC_THISCALL S4R_XmlComment_ConstructComment(XmlComment *self, game::COwnedObjectList *owner,
                                                        const msvc6::MsvcString *source)
{
    self->ConstructComment(owner, source);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

XmlComment *CC_THISCALL S4R_XmlComment_ConstructCommentWithDefaultOwner(XmlComment *self, const msvc6::MsvcString *source)
{
    self->ConstructCommentWithDefaultOwner(source);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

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
