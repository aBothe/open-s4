/**
 * @file XmlProcessingInstruction_Write.cpp
 * @brief io::xml::XmlProcessingInstruction::Write (0x5A24A0): the instruction's text writer (vtable 0x604DC4, slot 5)
 */

#include "io/xml/XmlProcessingInstruction.hpp"

namespace io {
namespace xml {

/* 0x5A24A0 (thiscall, one stack argument: the XML text writer; ret 4). The name is the node's name (+4). The space and the value
 * are written only when the value is not empty. */
void XmlProcessingInstruction::Write(XmlTextWriter *writer)
{
    writer->EnterLevel();
    writer->flag11 = 0;
    msvc6::MsvcString *const out = writer->output;
    msvcp_string_append(out, "<?", 2);
    writer->flag11 = 0;
    if (name.len != 0)
        msvcp_string_append(out, name.CStr(), name.len);
    if (value.len != 0) {
        writer->flag11 = 0;
        msvcp_string_append(out, " ", 1);
        writer->flag11 = 0;
        msvcp_string_append(out, value.CStr(), value.len);
    }
    writer->flag11 = 0;
    msvcp_string_append(out, "?>", 2);
    writer->FlushPending();
    writer->MarkLevelLeft();
}

} // namespace xml
} // namespace io

namespace io::xml {

void CC_THISCALL S4R_XmlProcessingInstruction_Write(io::xml::XmlProcessingInstruction *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace io::xml
