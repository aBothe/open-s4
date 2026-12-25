/*
 * NDataDeclaration: the NDATA part of an unparsed entity declaration (guess; the owner class is not known).
 *
 *   0x58C6B0 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al; guess: ReadNDataDecl):
 *            SkipBlanks, then "NDATA" (false with the state restored when it does not match; false without restore when
 *            SkipBlanks fails), then SkipBlanks and a name (0x58AE20); a failure raises error 0x27. Returns true.
 */
#ifndef S4R_IO_XML_NDATADECLARATION_HPP
#define S4R_IO_XML_NDATADECLARATION_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class NDataDeclaration {
public:
    /* 0x58C6B0 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al) */
    static bool ReadNDataDecl(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58C6B0: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_NDataDeclaration_ReadNDataDecl(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
