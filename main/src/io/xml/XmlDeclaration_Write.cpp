/**
 * @file XmlDeclaration_Write.cpp
 * @brief io::xml::XmlDeclaration::Write (0x5A28D0): the text writer of the object that holds the declaration's strings.
 *   The entry 0x604E08 is slot 5 of the vtable 0x604DF4 (XmlDocument), so the object's vptr is 0x604DF4 and the function is the
 *   document's slot 5 (see XmlDeclaration.hpp). The layout used here (version +0x2C, encoding +0x3C, child vector +0x1C) is the
 *   one of that object: the child vector is read by 0x5A1A50 at this+0x1C and this+0x20, as the original does.
 */

#include "io/xml/XmlDeclaration.hpp"
#include "game/COwnedObjectList.hpp"

namespace io {
namespace xml {

/* 0x5A28D0 (thiscall, one stack argument: the XML text writer; ret 4; returns eax). The version and the encoding are the
 * object's MsvcString fields (a null text is written as the empty string, as CStr does). The standalone flag is not written.
 * The child walk at the end (0x5A1A50, CallElementsSlot5) runs on the object's first 0x2C bytes, which hold the element vector
 * (begin at +0x1C, end at +0x20) of game::COwnedObjectList; its eax result is returned as the original leaves it. */
void **XmlDeclaration::Write(XmlTextWriter *writer)
{
    writer->flag11 = 0;
    msvc6::MsvcString *const out = writer->output;
    msvcp_string_append(out, "<?xml version=\"", 15);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, version.CStr(), version.len);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, "\" encoding=\"", 12);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, encoding.CStr(), encoding.len);
    writer->flag11 = 0;
    msvcp_string_append(writer->output, "\"?>", 3);
    writer->FlushPending();
    return reinterpret_cast<game::COwnedObjectList *>(this)->CallElementsSlot5(writer);
}

} // namespace xml
} // namespace io

namespace io::xml {

void **CC_THISCALL S4R_XmlDeclaration_Write(io::xml::XmlDeclaration *self, io::xml::XmlTextWriter *writer)
{
    void **const result = self->Write(writer);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace io::xml
