/*
 * XmlProlog: the prolog of a document in the XML reader (guess: the owner class is the document object of 0x593850;
 * its name is a guess from the steps it runs).
 *
 *   0x58B120 Read (thiscall, the owner in ecx, one argument: the reader; ret 4; no result is used by the callers):
 *            XmlDeclaration::Read on the owner (0x58B150), then ReadRepeated (0x58B560) on the owner, then
 *            DocTypeDeclaration::ReadDocTypeDecl (0x58B5A0) on the sub-object at owner+0x54; when that returns true,
 *            ReadRepeated (0x58B560) on the owner again.
 */
#ifndef S4R_IO_XML_XMLPROLOG_HPP
#define S4R_IO_XML_XMLPROLOG_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class XmlProlog {
public:
    /* 0x58B120 (thiscall, the owner in ecx, one argument: the reader; ret 4; no result) */
    static void Read(void *owner, TextLineReader *reader);
};

/* thunk of 0x58B120: thiscall (the owner in ecx), one stack argument (the reader), ret 4 */
void CC_THISCALL S4R_XmlProlog_Read(void *owner, TextLineReader *reader); /* 0x58B120; ret 4 */

} // namespace xml
} // namespace io

#endif
