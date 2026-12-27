/**
 * @file XmlComment_Write.cpp
 * @brief io::xml::XmlComment::Write (0x5A22D0): the comment's text writer (vtable 0x604DAC, slot 5)
 */

#include "io/xml/XmlComment.hpp"

namespace io {
namespace xml {

/* 0x5A22D0 (thiscall, one stack argument: the XML text writer; ret 4). Output order: a level is entered, "<!--", the value (when
 * it is not empty), "-->", the pending line feed (FlushPending), then the level is left (MarkLevelLeft, without the suspended test). */
void XmlComment::Write(XmlTextWriter *writer)
{
    writer->EnterLevel();
    writer->flag11 = 0;
    msvc6::MsvcString *const out = writer->output;
    msvcp_string_append(out, "<!--", 4);
    writer->flag11 = 0;
    if (value.len != 0)
        msvcp_string_append(out, value.CStr(), value.len);
    writer->flag11 = 0;
    msvcp_string_append(out, "-->", 3);
    writer->FlushPending();
    writer->MarkLevelLeft();
}


void CC_THISCALL S4R_XmlComment_Write(io::xml::XmlComment *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace xml
} // namespace io
