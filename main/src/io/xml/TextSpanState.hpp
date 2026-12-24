/* io/xml/TextSpanState.hpp - the saved start of a text span, passed to the original string helper 0x58DFF0.
 * Layout (the frame of the callers 0x58B240 and 0x58B360, which build it on the stack):
 *   +0x00: reader, the TextLineReader the span is read from (0x58DFF0 reads reader->pos at +0x08)
 *   +0x04: start, the read position before the first character of the span
 *   +0x08: line, the line at the start (kept; 0x58DFF0 does not read it)
 *   +0x0C: column, the column at the start (kept; 0x58DFF0 does not read it)
 */
#ifndef S4R_IO_XML_TEXTSPANSTATE_HPP
#define S4R_IO_XML_TEXTSPANSTATE_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

struct TextSpanState {
    TextLineReader *reader;  /* +0x00 */
    uint8_t *start;          /* +0x04 */
    uint32_t line;           /* +0x08 */
    uint32_t column;         /* +0x0C */
};

static_assert(offsetof(TextSpanState, reader) == 0x00, "reader");
static_assert(offsetof(TextSpanState, start) == 0x04, "start");
static_assert(offsetof(TextSpanState, line) == 0x08, "line");
static_assert(offsetof(TextSpanState, column) == 0x0C, "column");

} // namespace xml
} // namespace io

#endif
