/**
 * @file XmlCDataNode.cpp
 * @brief XmlCDataNode: the "#cdata-section" node of the XML reader (guess; see XmlCDataNode.hpp)
 * @details
 *   Functions 0x5932A0 and 0x5933E0 of S4_Main.exe. The base constructor 0x58EF50 is XmlNode::Construct. The destructor of
 *   vtable 0x604DDC is still original.
 */

#include "io/xml/XmlCDataNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the CDATA node */
constexpr uint32_t kXmlCDataNodeVtable = 0x00604DDCu;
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

void CC_THISCALL S4R_XmlCDataNode_ConstructCData(XmlCDataNode *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *value)
{
    self->ConstructCData(owner, value);
}

void CC_THISCALL S4R_XmlCDataNode_ConstructCDataWithDefaultOwner(XmlCDataNode *self, const msvc6::MsvcString *value)
{
    self->ConstructCDataWithDefaultOwner(value);
}

} // namespace xml
} // namespace io
