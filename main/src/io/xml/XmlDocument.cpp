/**
 * @file XmlDocument.cpp
 * @brief XmlDocument: the document object of the XML reader (guess; see XmlDocument.hpp)
 * @details
 *   Functions 0x593850 (constructor), 0x593A40 (destructor body) and 0x593FB0 (IsKind) of S4_Main.exe.
 */

#include "io/xml/XmlDocument.hpp"
#include "io/xml/XmlNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a document (DOCUMENT_NODE) */
constexpr uint32_t kXmlDocumentKind = 9u;
/* the vtable of the document (slot 3 is IsKind, slot 5 is XmlDeclaration::Write) */
constexpr uint32_t kXmlDocumentVtable = 0x00604DF4u;

/* the string part of the constructor: the fields are zeroed, then the text is assigned (the original's _Grow, copy and _Eos).
 * The allocator byte is set to 0; the original copies an uninitialised stack byte there, which nothing reads. */
void AssignFreshText(msvc6::MsvcString *target, const char *text)
{
    target->allocator = 0;
    target->ptr = nullptr;
    target->len = 0;
    target->res = 0;
    target->Assign(text);
}
} // namespace

/* 0x593850 (thiscall, no arguments; ret 0; returns this):
 *   name = "#document" (a temporary); COwnedObjectList::Construct(DefaultOwnerList, &name) (0x58F6E0); the temporary is released;
 *   version = "1.0"; encoding = "UTF-8"; standalone = 1; +0x50 = 0; +0x54 = this (0x58B590 stores its argument, a plain
 *   `mov [eax], ecx`); vtable = 0x604DF4 last.
 *   Unwinding (handler 0x5BFE09, FuncInfo 0x61D8E8, no try blocks; the states are bytes in the frame):
 *     state 0: the name temporary is destroyed (ebp-0x1C)
 *     state 1: the list is under construction, the name is still alive (goes to state 0)
 *     state 2: the list is built and the name is released; unwinding destroys the list body (0x58F740)
 *     state 3: the version is built (goes to state 2): its string is destroyed (+0x2C)
 *     state 4: the encoding is built (goes to state 3): its string is destroyed (+0x3C)
 *   The guards below run in the reverse order of their declarations, as the states do. */
XmlDocument *XmlDocument::ConstructDocument()
{
    msvc6::MsvcString name;
    AssignFreshText(&name, "#document");
    msvc6::UnwindGuard releaseName([&name] { name.Free(); });
    COwnedObjectList::Construct(XmlNode::DefaultOwnerList(), &name);
    name.ReleaseShared();
    releaseName.Dismiss();

    msvc6::UnwindGuard destroyList([this] { COwnedObjectList::DestroyBody(); });

    AssignFreshText(&version, "1.0");
    msvc6::UnwindGuard releaseVersion([this] { version.Free(); });
    AssignFreshText(&encoding, "UTF-8");
    msvc6::UnwindGuard releaseEncoding([this] { encoding.Free(); });

    standalone = 1;
    reserved50 = 0;
    selfPointer = this;
    vtable = reinterpret_cast<void *>(kXmlDocumentVtable);

    releaseEncoding.Dismiss();
    releaseVersion.Dismiss();
    destroyList.Dismiss();
    return this;
}

/* 0x593A40 (thiscall, no arguments; ret 0): the encoding (+0x3C, its buffer pointer is at +0x40) is released, then the version
 * (+0x2C, pointer at +0x30), then the base body 0x58F740. Each release clears the three fields. */
void XmlDocument::DestroyDocumentBody()
{
    encoding.ReleaseShared();
    version.ReleaseShared();
    COwnedObjectList::DestroyBody();
}

/* 0x593FB0 (slot 3): kind == 9. The original returns al; the other path returns the false of 0x58F100. */
bool XmlDocument::IsKind(uint32_t kind)
{
    return kind == kXmlDocumentKind;
}

XmlDocument *CC_THISCALL S4R_XmlDocument_ConstructDocument(XmlDocument *self)
{
    XmlDocument *const result = self->ConstructDocument();
    S4R_NO_TAIL_JUMP();
    return result; /* the original returns this in eax */
}

void CC_THISCALL S4R_XmlDocument_DestroyDocumentBody(XmlDocument *self)
{
    self->DestroyDocumentBody();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_XmlDocument_IsKind(XmlDocument *self, uint32_t kind)
{
    (void)self;
    return XmlDocument::IsKind(kind);
}

} // namespace xml
} // namespace io
