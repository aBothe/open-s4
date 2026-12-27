/**
 * @file XmlElement_Write.cpp
 * @brief io::xml::XmlElement::Write (0x5A1FF0): the element's text writer (vtable 0x604D94, slot 5)
 */

#include "io/xml/XmlElement.hpp"

namespace io {
namespace xml {

/* 0x5A1FF0 (thiscall, one stack argument: the XML text writer; ret 4). The element has children when its child vector holds at
 * least one slot: the test is (end - begin) with the low two bits masked off, as the original does (a child vector of 2 bytes
 * counts as empty). The flag11 of the writer is cleared before every string write, as the original does. */
void XmlElement::Write(XmlTextWriter *writer)
{
    writer->EnterLevel();
    writer->flag11 = 0;
    msvc6::MsvcString *const out = writer->output;
    msvcp_string_append(out, "<", 1);
    writer->flag11 = 0;
    msvcp_string_append_substr(out, &name, 0, MSVCP60_npos);

    for (void **attribute = attributeBegin; attribute < attributeEnd; ++attribute) {
        writer->flag11 = 0;
        msvcp_string_append(writer->output, " ", 1);
        reinterpret_cast<void (CC_THISCALL *)(void *, XmlTextWriter *)>(VFUNC(*attribute, 5))(*attribute, writer);
    }

    const bool hasChildren = begin != nullptr
        && ((reinterpret_cast<uint32_t>(end) - reinterpret_cast<uint32_t>(begin)) & ~static_cast<uint32_t>(3)) != 0;
    if (hasChildren) {
        writer->flag11 = 0;
        msvcp_string_append(writer->output, ">", 1);
        CallElementsSlot5(writer);
        writer->LeaveLevel();
        writer->flag11 = 0;
        msvcp_string_append(writer->output, "</", 2);
        writer->flag11 = 0;
        msvcp_string_append_substr(writer->output, &name, 0, MSVCP60_npos);
        writer->flag11 = 0;
        msvcp_string_append(writer->output, ">", 1);
    } else {
        writer->flag11 = 0;
        msvcp_string_append(writer->output, "/>", 2);
        writer->MarkLevelLeft();
    }
}

} // namespace xml
} // namespace io

namespace io::xml {

void CC_THISCALL S4R_XmlElement_Write(io::xml::XmlElement *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace io::xml
