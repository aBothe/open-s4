/*
 * ContentParticle: one content particle of an <!ELEMENT> content model (guess; the owner class is not known).
 *
 *   0x58BC90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al; guess: ReadContentParticle):
 *            a name (0x58AE20), or else a group (ElementContentModel::ReadGroup, 0x58BBF0); then an optional occurrence
 *            suffix '*', '+' or '?' (one character is stepped back when there is none). False when neither follows.
 */
#ifndef S4R_IO_XML_CONTENTPARTICLE_HPP
#define S4R_IO_XML_CONTENTPARTICLE_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class ContentParticle {
public:
    /* 0x58BC90 (thiscall, the owner in ecx, one argument: the reader; ret 4; bool in al) */
    static bool ReadContentParticle(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58BC90: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_ContentParticle_ReadContentParticle(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
