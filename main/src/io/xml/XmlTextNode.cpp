/**
 * @file XmlTextNode.cpp
 * @brief XmlTextNode: the text node of the XML reader (guess; see XmlTextNode.hpp)
 * @details
 *   Functions 0x58F240, 0x58F260, 0x58F2B0 (ConstructText) and 0x58F660 (CloneWithOwner) of S4_Main.exe. The other constructor,
 *   0x58F120, is still original (see XmlNode.hpp).
 */

#include "io/xml/XmlTextNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the text node */
constexpr uint32_t kXmlTextNodeVtable = 0x00604D00u;
/* the size of an XmlTextNode object (the operator new argument of the original, 0x58F660) */
constexpr uint32_t kXmlTextNodeSize = 0x28u;
/* the name of the node, built in a temporary string by the original */
constexpr char kXmlTextNodeName[] = "#text";
} // namespace

/* 0x58F2B0 (thiscall, two stack arguments: the owner list, the value; ret 8; returns this). The original, in order:
 *   temp = "#text"; XmlNode base constructor(owner, temp); release temp (count byte, delete at 0 or 0xFF);
 *   value.allocator = source.allocator; value.ptr = 0; len = 0; res = 0; value.assign(source, 0, npos);
 *   vtable = 0x604D00. A throw in the assign destroys the base part (XmlNode::DestroyBase, 0x58F0B0). */
XmlTextNode *XmlTextNode::ConstructText(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    msvc6::MsvcString name;
    name.Init(kXmlTextNodeName);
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
    vtable = reinterpret_cast<void *>(kXmlTextNodeVtable);
    return this;
}

/* 0x58F660 (vtable 0x604D00 slot 4, thiscall, one stack argument: the owner list; ret 4; returns the new node or null). The original:
 *   storage = operator new(0x28); if storage != 0: node = ConstructText(storage, owner, &this->value) (the value of this node is
 *   copied); a throw frees the storage (the state-0 action 0x5BF900 is operator delete). */
XmlTextNode *XmlTextNode::CloneWithOwner(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlTextNodeSize);
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    XmlTextNode *clone = nullptr;
    if (storage != nullptr) {
        clone = reinterpret_cast<XmlTextNode *>(storage)->ConstructText(owner, &value);
    }
    releaseStorage.Dismiss();
    return clone;
}

XmlTextNode *CC_THISCALL S4R_XmlTextNode_ConstructText(XmlTextNode *self, game::COwnedObjectList *owner,
                                                       const msvc6::MsvcString *source)
{
    self->ConstructText(owner, source);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

XmlTextNode *CC_THISCALL S4R_XmlTextNode_CloneWithOwner(XmlTextNode *self, game::COwnedObjectList *owner)
{
    XmlTextNode *clone = self->CloneWithOwner(owner);
    S4R_NO_TAIL_JUMP();
    return clone;
}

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
