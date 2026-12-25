/*
 * ParameterEntityRef: a parameter entity reference '%' name ';' (guess; the owner class is not known).
 *
 *   0x58B6F0 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al; guess: ReadParameterEntityRef):
 *            false when the reader is not at '%'. Else a name (0x58AE20) and ';' are required; a failure of either raises
 *            error 0x1B (through 0x58AA20). Returns true.
 */
#ifndef S4R_IO_XML_PARAMETERENTITYREF_HPP
#define S4R_IO_XML_PARAMETERENTITYREF_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class ParameterEntityRef {
public:
    /* 0x58B6F0 (thiscall, the owner in ecx and not used, one argument: the reader; ret 4; bool in al) */
    static bool ReadParameterEntityRef(void *owner, TextLineReader *reader);
};

/* the thunk of 0x58B6F0: thiscall (the owner in ecx), one argument (the reader), ret 4; bool in al */
bool CC_THISCALL S4R_ParameterEntityRef_ReadParameterEntityRef(void *owner, TextLineReader *reader);

} // namespace xml
} // namespace io

#endif
