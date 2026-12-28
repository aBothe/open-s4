/*
 * BBSupportText.hpp - engine::bbsupport::BBSupportText: the text helper of BB_Support.dll (image base 0x18000000). The class is a
 * guess: the function has no this and no state; its use (the trace file path) is in GetTraceFilePath and OpenTraceFile.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTTEXT_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTTEXT_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportText {
public:
    /* 0x18003872 (cdecl, one argument: the text; plain ret, eax): reads three characters of the text and returns
       100 * c0 + 10 * c1 + c2 - 5328 (the digit values of the characters, computed on the raw character codes), or -1 when the
       text is null or a character is not a digit. The digit test is a signed compare, so a character below '0' passes it (the
       original's behaviour is kept); the text is read up to its third character */
    static int32_t ParseThreeDigitNumber(const char *text);
};

/* the hook thunk: keeps the cdecl convention and the plain ret of its original entry */
int32_t CC_CDECL S4R_BBSupportText_ParseThreeDigitNumber(const char *text);

} /* namespace bbsupport */
} /* namespace engine */

#endif
