/**
 * @file XmlDocument.cpp
 * @brief XmlDocument: the document node of the XML reader (guess; see XmlDocument.hpp)
 * @details
 *   Function 0x593FB0 of S4_Main.exe (slot 3 of vtable 0x604DF4).
 */

#include "io/xml/XmlDocument.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of a document (DOCUMENT_NODE) */
constexpr uint32_t kXmlDocumentKind = 9u;
} // namespace

/* 0x593FB0 (slot 3): kind == 9. The original returns al; the other path returns the false of 0x58F100. */
bool XmlDocument::IsKind(uint32_t kind)
{
    return kind == kXmlDocumentKind;
}

bool CC_THISCALL S4R_XmlDocument_IsKind(XmlDocument *self, uint32_t kind)
{
    (void)self;
    return XmlDocument::IsKind(kind);
}

} // namespace xml
} // namespace io
