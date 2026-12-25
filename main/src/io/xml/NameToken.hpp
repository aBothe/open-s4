/*
 * NameToken: the XML name readers (guess; the owner class is not known).
 *
 *   0x58AE20 (ReadName; thiscall, the reader in ecx, one argument: the out slot; ret 4; bool in al): the first character must be
 *            a letter, '_' or ':' (else it is stepped back and false returned). Name characters follow (letters, digits, '.', '-',
 *            '_', ':', 0xB7, 0xC0-0xD6, 0xD8-0xF6, 0xF8-0xFF); the last one read is stepped back. The text from the saved position
 *            to the current one is assigned to the out slot through 0x58DFF0 (thiscall, this = the saved frame, the out slot and a
 *            false flag, ret 8). Returns true.
 *   0x58AEE0 (ReadNmtoken; same convention): at least one name character (the same set as above, digits and '-' included
 *            as the first character too); otherwise identical.
 */
#ifndef S4R_IO_XML_NAMETOKEN_HPP
#define S4R_IO_XML_NAMETOKEN_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"
#include "io/xml/ReadNameSlot.hpp"

namespace io {
namespace xml {

class NameToken {
public:
    /* 0x58AE20 (thiscall, the reader in ecx, one argument: the out slot; ret 4; bool in al) */
    static bool ReadName(TextLineReader *reader, ReadNameSlot *out);

    /* 0x58AEE0 (thiscall, the reader in ecx, one argument: the out slot; ret 4; bool in al) */
    static bool ReadNmtoken(TextLineReader *reader, ReadNameSlot *out);

private:
    /* the frame the original builds on its stack for 0x58DFF0: its address is the this of that call. The first dword is the
     * reader (0x58DFF0 reads reader->pos through it), the second is the saved position (the start of the text). */
    struct SavedSpan {
        TextLineReader *reader;  /* +0x00 */
        uint8_t *pos;            /* +0x04 */
        uint32_t line;           /* +0x08 */
        uint32_t column;         /* +0x0C */
    };
    static_assert(offsetof(SavedSpan, reader) == 0x00, "reader");
    static_assert(offsetof(SavedSpan, pos) == 0x04, "pos");
    static_assert(offsetof(SavedSpan, line) == 0x08, "line");
    static_assert(offsetof(SavedSpan, column) == 0x0C, "column");

    static bool IsNameStartChar(uint8_t c);
    static bool IsNameChar(uint8_t c);

    /* 0x58DFF0 (thiscall, this = the frame, two arguments: the out slot and a false flag; ret 8): the text from the saved
     * position to the reader's position is assigned to out */
    static void AssignSpan(SavedSpan *span, ReadNameSlot *out);
};

/* the thunks of 0x58AE20 and 0x58AEE0: thiscall (the reader in ecx), one argument (the out slot), ret 4; bool in al */
bool CC_THISCALL S4R_NameToken_ReadName(TextLineReader *reader, ReadNameSlot *out);
bool CC_THISCALL S4R_NameToken_ReadNmtoken(TextLineReader *reader, ReadNameSlot *out);

} // namespace xml
} // namespace io

#endif
