/* io/xml/XmlParseError.hpp - the parse error object that the XML reader throws (16 bytes; the reader's RaiseError builds it
 * on the stack in TextLineReader.cpp, and the original constructor 0x58DFA0 builds it on the heap or on the stack of a caller).
 *
 * Layout, from 0x58DFA0 (thiscall, three arguments: code, line, column; ret 0xC) and 0x58AA20:
 *   +0x00: vptr 0x00604CD8 (the object's own vtable; its base part 0x00604CDC is stored first by the base constructor
 *          0x594060 and overwritten by the derived constructor, so only 0x604CD8 is stored here)
 *   +0x04: code, the error number of the reader (for example 0x11 for the version, 0x12 for "?>")
 *   +0x08: line, the reader's line when the error was raised
 *   +0x0C: column, the reader's column when the error was raised
 *
 * Name: a guess (the throw info 0x61CB30 is the only other source of a type name). The base vtable 0x604CDC belongs to
 * game::unnamed::CUnnamedVptrB, whose store is done here with StoreVtable.
 *
 * Functions:
 *   0x58DFA0 Construct (thiscall, three arguments; ret 0xC; returns this in eax)
 *   0x58DFD0 ScalarDeletingDtor (thiscall, one argument: flags; ret 4; returns this in eax)
 *
 * The C++ type of the thrown object in the original's throw info (0x61CB30) is AdvXMLParser::ParsingException.
 */
#ifndef S4R_IO_XML_XMLPARSEERROR_HPP
#define S4R_IO_XML_XMLPARSEERROR_HPP

#include "msvc6.h"

namespace io {
namespace xml {

class XmlParseError {
public:
    /* 0x58DFA0 (thiscall, three arguments: code, line, column; ret 0xC; returns this in eax) */
    void *Construct(uint32_t code, uint32_t line, uint32_t column);

    /* 0x58AA50 (thiscall, one argument: the source object; ret 4; returns this in eax; guess: copy constructor): the base vptr
     * 0x604CDC, then code, line and column copied from the source, then the vptr 0x604CD8 */
    void *CopyConstruct(const XmlParseError *other);

    /* 0x58DFD0 (thiscall, one argument: flags; ret 4; returns this in eax): the base store of 0x604CDC, then operator
     * delete (0x5AFEF6) of the object when bit 0 of flags is set */
    void *ScalarDeletingDtor(uint32_t flags);

    /* +0x00: the vptr 0x00604CD8 */
    uint32_t vptr;
    /* +0x04 */
    uint32_t code;
    /* +0x08 */
    uint32_t line;
    /* +0x0C */
    uint32_t column;
};

static_assert(offsetof(XmlParseError, vptr) == 0x00, "vptr");
static_assert(offsetof(XmlParseError, code) == 0x04, "code");
static_assert(offsetof(XmlParseError, line) == 0x08, "line");
static_assert(offsetof(XmlParseError, column) == 0x0C, "column");
static_assert(sizeof(XmlParseError) == 0x10, "size");

} // namespace xml
} // namespace io

/* hook thunks: the original calling conventions */
void *CC_THISCALL S4R_XmlParseError_Construct(io::xml::XmlParseError *self, uint32_t code, uint32_t line, uint32_t column); /* 0x58DFA0 */
void *CC_THISCALL S4R_XmlParseError_CopyConstruct(io::xml::XmlParseError *self, const io::xml::XmlParseError *other); /* 0x58AA50 */
void *CC_THISCALL S4R_XmlParseError_ScalarDeletingDtor(io::xml::XmlParseError *self, uint32_t flags); /* 0x58DFD0 */

#endif
