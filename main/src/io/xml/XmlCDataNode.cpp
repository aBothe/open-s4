/**
 * @file XmlCDataNode.cpp
 * @brief XmlCDataNode: the "#cdata-section" node of the XML reader (guess; see XmlCDataNode.hpp)
 * @details
 *   Functions 0x5932A0 and 0x5933E0 of S4_Main.exe, and the destructor 0x5933C0 (scalar deleting) with its body 0x58EA50. The
 *   base constructor 0x58EF50 is XmlNode::Construct.
 */

#include "io/xml/XmlCDataNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the CDATA node */
constexpr uint32_t kXmlCDataNodeVtable = 0x00604DDCu;
/* the DOM node type of the CDATA section (CDATA_SECTION_NODE) */
constexpr uint32_t kXmlCDataNodeKind = 4u;
/* the name of the node, built in a temporary string by the original (14 characters) */
constexpr char kXmlCDataNodeName[] = "#cdata-section";
} // namespace

/* 0x5933E0 (thiscall, two stack arguments: owner, value; ret 8). The original, in order:
 *   temp = "#cdata-section"; XmlNode base constructor(owner, temp); release temp (count byte, delete at 0 or 0xFF);
 *   value.allocator = source.allocator; value.ptr = 0; len = 0; res = 0; value.assign(source, 0, npos);
 *   vtable = 0x604DDC. */
void XmlCDataNode::ConstructCData(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    msvc6::MsvcString name;
    name.Init(kXmlCDataNodeName);
    msvc6::UnwindGuard releaseName([&] { name.ReleaseShared(); });
    XmlNode::Construct(owner, &name);
    releaseName.Dismiss();
    name.ReleaseShared();

    value.allocator = source->allocator;
    value.ptr = nullptr;
    value.len = 0;
    value.res = 0;
    value.Assign(*source);
    vtable = reinterpret_cast<void *>(kXmlCDataNodeVtable);
}

/* 0x5932A0 (thiscall, one stack argument: value; ret 4): the same, with the owner list of the global 0x00A32A60. */
void XmlCDataNode::ConstructCDataWithDefaultOwner(const msvc6::MsvcString *source)
{
    ConstructCData(XmlNode::DefaultOwnerList(), source);
}

/* 0x593770 (slot 3 of vtable 0x604DDC): kind == 4; the original reads the argument from [esp+4] and returns al. */
bool XmlCDataNode::IsKind(uint32_t kind)
{
    return kind == kXmlCDataNodeKind;
}

bool CC_THISCALL S4R_XmlCDataNode_IsKind(XmlCDataNode *self, uint32_t kind)
{
    (void)self;
    return XmlCDataNode::IsKind(kind);
}

/* 0x58EA50 (thiscall, no arguments; ret 0): value released (count byte, operator delete at 0 or 0xFF; then cleared), and the
 * base part 0x58F0B0 (XmlNode::DestroyBase) runs last, so the vtable ends as XmlNode's. The derived vtable is not written here. */
void XmlCDataNode::DestroyBody()
{
    value.ReleaseShared();
    DestroyBase();
}

/* 0x5933C0 (thiscall, one stack argument: the flags; ret 4; this in eax): the derived body, then operator delete when bit 0 of
 * the flags is set. */
XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ScalarDeletingDtor(XmlCDataNode *self, uint32_t flags)
{
    self->DestroyBody();
    if (flags & 1) {
        msvc6::OperatorDelete(self);
    }
    return self;
}

void CC_THISCALL S4R_XmlCDataNode_DestroyBody(XmlCDataNode *self)
{
    self->DestroyBody();
}

XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ConstructCData(XmlCDataNode *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *value)
{
    self->ConstructCData(owner, value);
    return self; /* the original returns this in eax; the callers use it */
}

XmlCDataNode *CC_THISCALL S4R_XmlCDataNode_ConstructCDataWithDefaultOwner(XmlCDataNode *self, const msvc6::MsvcString *value)
{
    self->ConstructCDataWithDefaultOwner(value);
    return self; /* the original returns this in eax; the callers use it */
}

} // namespace xml
} // namespace io
