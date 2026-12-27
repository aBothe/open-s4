/**
 * @file XmlTextWriter_FlushPending.cpp
 * @brief io::xml::XmlTextWriter::FlushPending (0x5A16D0): appends a line break to the output text
 */

#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

/* 0x5A16D0 (thiscall, no arguments; ret 0). Nothing happens when the writer is suspended (bit 0 of the suspended flag) or the
 * flag11 is set. Otherwise the output gets one more character, a line feed, at its end: the length is checked against npos
 * (the import _Xlen throws when the string cannot grow), the buffer is copied (_Copy) when it is shared (its count byte is
 * neither 0 nor 0xFF) or when its reserve is too small, then the line feed is written and the string is terminated.
 * The length is never zero here (it is the old length plus one), so the original's zero-length branches are not needed. */
void XmlTextWriter::FlushPending()
{
    if ((suspended & 1) != 0 || flag11 != 0)
        return;

    msvc6::MsvcString *const text = output;
    if (*msvcp_string_npos - text->len <= 1)
        msvcp_xlen();
    const uint32_t newLength = text->len + 1;
    if (newLength > 0xFFFFFFFDu)
        msvcp_xlen();

    const uint8_t countByte = text->ptr != nullptr ? static_cast<uint8_t>(text->ptr[-1]) : 0;
    if (text->ptr != nullptr && countByte != 0 && countByte != 0xFF)
        msvcp_string_copy_buffer(text, newLength);
    else if (text->res < newLength)
        msvcp_string_copy_buffer(text, newLength);

    text->ptr[text->len] = '\n';
    text->len = newLength;
    text->ptr[newLength] = 0;
    flag11 = 1;
}

} // namespace xml
} // namespace io

void CC_THISCALL S4R_XmlTextWriter_FlushPending(io::xml::XmlTextWriter *self)
{
    self->FlushPending();
    S4R_NO_TAIL_JUMP();
}
