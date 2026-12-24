/**
 * @file XmlElement.cpp
 * @brief XmlElement: the element node of the XML reader (guess; see XmlElement.hpp)
 * @details
 *   Function 0x591900 of S4_Main.exe (slot 3 of vtable 0x604D94).
 */

#include "io/xml/XmlElement.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of an element (ELEMENT_NODE) */
constexpr uint32_t kXmlElementKind = 1u;
} // namespace

/* 0x591900 (slot 3): kind == 1. The original returns al; the other path returns the false of 0x58F100. */
bool XmlElement::IsKind(uint32_t kind)
{
    return kind == kXmlElementKind;
}

bool CC_THISCALL S4R_XmlElement_IsKind(XmlElement *self, uint32_t kind)
{
    (void)self;
    return XmlElement::IsKind(kind);
}

} // namespace xml
} // namespace io
