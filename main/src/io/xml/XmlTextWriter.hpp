/* io/xml/XmlTextWriter.hpp - the nesting state of the XML text writer (namespace io::xml; the class name is a GUESS from the
 * use: its functions bracket every element of the written text and call the writer's line functions 0x5A16D0 and 0x5A1570).
 *
 * Layout, from 0x5A1660 (EnterLevel), 0x5A1690 (LeaveLevel), 0x5A16D0 and 0x5A1570 (the line functions, not rebuilt):
 *   +0x00 suspended flag (byte): bit 0 set means the level changes are not written (both functions do nothing then)
 *   +0x04 unknown (a char pointer read by 0x5A1570; not used by the two functions here)
 *   +0x08 output: a pointer to the text being written (a std::string object: buffer pointer at +4, length at +8)
 *   +0x0C depth (int32): the nesting level; EnterLevel adds one, LeaveLevel takes one away
 *   +0x10 pending flag (byte): 1 after LeaveLevel, 0 after EnterLevel; a pending flag makes LeaveLevel run the line functions
 *   +0x11 flag (byte): cleared by 0x5A1570 and tested by 0x5A16D0; not used by the two functions here
 *
 * Ported here:
 *   0x5A1660 EnterLevel (thiscall, no arguments; ret 0): depth + 1 is stored first; when not suspended the line
 *            functions run (FlushPending, then CloseLine) and the pending flag is cleared.
 *   0x5A1690 LeaveLevel (thiscall, no arguments; ret 0): when not suspended, the line functions run first if the pending flag
 *            is set, then the pending flag is set and depth - 1 is stored. The depth is read after the calls, as the original does.
 *   0x5A16D0 FlushPending (thiscall, no arguments; ret 0): appends a line feed to the output (XmlTextWriter_FlushPending.cpp).
 * Not ported (called by its address, thiscall, no arguments, plain ret): 0x5A1570 (CloseLine; the name is a guess).
 */
#ifndef S4R_IO_XML_XMLTEXTWRITER_HPP
#define S4R_IO_XML_XMLTEXTWRITER_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace io {
namespace xml {

class XmlTextWriter {
public:
    /* 0x5A1660 (thiscall, no arguments; ret 0): one level deeper; the line functions run when not suspended */
    void EnterLevel();

    /* 0x5A1690 (thiscall, no arguments; ret 0): one level up; the pending line functions run first when not suspended */
    void LeaveLevel();

    /* 0x5A16C0 (thiscall, no arguments; ret 0): the part of LeaveLevel after its checks: the pending flag is set, the depth goes down.
     * The comment and the other writers call it directly, without the suspended test. */
    void MarkLevelLeft();

    /* 0x5A16D0 (thiscall, no arguments; ret 0): appends a line feed to the output (the name is a guess) */
    void FlushPending();

    /* 0x5A1570 (thiscall, no arguments; ret 0): the original, called by its address (guess: closes the current line) */
    void CloseLine();

    uint8_t             suspended;   /* +0x00 */
    void               *unknown04;   /* +0x04 */
    msvc6::MsvcString  *output;      /* +0x08 */
    int32_t             depth;       /* +0x0C */
    uint8_t             pending;     /* +0x10 */
    uint8_t             flag11;      /* +0x11 */
};

static_assert(offsetof(XmlTextWriter, suspended) == 0x00, "suspended");
static_assert(offsetof(XmlTextWriter, unknown04) == 0x04, "unknown04");
static_assert(offsetof(XmlTextWriter, output) == 0x08, "output");
static_assert(offsetof(XmlTextWriter, depth) == 0x0C, "depth");
static_assert(offsetof(XmlTextWriter, pending) == 0x10, "pending");
static_assert(offsetof(XmlTextWriter, flag11) == 0x11, "flag11");

} // namespace xml
} // namespace io

/* thunks: the original calling conventions (this in ecx, no stack arguments, plain ret) */
void CC_THISCALL S4R_XmlTextWriter_EnterLevel(io::xml::XmlTextWriter *self); /* 0x5A1660; ret 0 */
void CC_THISCALL S4R_XmlTextWriter_LeaveLevel(io::xml::XmlTextWriter *self); /* 0x5A1690; ret 0 */
void CC_THISCALL S4R_XmlTextWriter_FlushPending(io::xml::XmlTextWriter *self); /* 0x5A16D0; ret 0 */
void CC_THISCALL S4R_XmlTextWriter_MarkLevelLeft(io::xml::XmlTextWriter *self); /* 0x5A16C0; ret 0 */

#endif
