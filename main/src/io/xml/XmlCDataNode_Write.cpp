/**
 * @file XmlCDataNode_Write.cpp
 * @brief io::xml::XmlCDataNode::Write (0x5A2700): the CDATA section's text writer (vtable 0x604DDC, slot 5)
 */

#include "io/xml/XmlCDataNode.hpp"

namespace io {
namespace xml {

/* 0x5A2700 (thiscall, one stack argument: the XML text writer; ret 4). The value is appended as it is; there is no escaping. */
void XmlCDataNode::Write(XmlTextWriter *writer)
{
    writer->EnterLevel();
    writer->flag11 = 0;
    msvc6::MsvcString *const out = writer->output;
    msvcp_string_append(out, "<![CDATA[", 9);
    writer->flag11 = 0;
    msvcp_string_append(out, value.CStr(), value.len);
    writer->flag11 = 0;
    msvcp_string_append(out, "]]>", 3);
    writer->FlushPending();
    writer->MarkLevelLeft();
}

} // namespace xml
} // namespace io

namespace io::xml {

void CC_THISCALL S4R_XmlCDataNode_Write(io::xml::XmlCDataNode *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace io::xml
