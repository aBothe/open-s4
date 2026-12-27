/**
 * @file AttDefaultList_Write.cpp
 * @brief io::xml::AttDefaultList::Write (0x5A1A80): the attribute default's text writer (vtable 0x604D30, slot 5 at 0x604D44)
 */

#include "io/xml/AttDefaultList.hpp"

namespace io {
namespace xml {

namespace {
/* the text written between the name and the value, and after the value */
constexpr char kValueOpen[] = "=\"";
constexpr char kValueClose[] = "\"";
} // namespace

/* 0x5A1A80 (thiscall, one stack argument: the XML text writer; ret 4). The name (+4) is written when it is not empty, then `="`,
 * then the children through their slot 5 (CallElementsSlot5, 0x5A1A50, which writes each element with the writer), then `"`.
 * The writer's flag at +0x11 is cleared before every append, as the other writers do. */
void AttDefaultList::Write(XmlTextWriter *writer)
{
    writer->flag11 = 0;
    if (name.len != 0)
        msvcp_string_append(writer->output, name.CStr(), name.len);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, kValueOpen, sizeof(kValueOpen) - 1);
    CallElementsSlot5(writer);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, kValueClose, sizeof(kValueClose) - 1);
}

} // namespace xml
} // namespace io

namespace io::xml {

void CC_THISCALL S4R_AttDefaultList_Write(io::xml::AttDefaultList *self, io::xml::XmlTextWriter *writer)
{
    self->Write(writer);
    S4R_NO_TAIL_JUMP();
}

} // namespace io::xml
