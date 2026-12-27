/**
 * @file XmlWhitespace.cpp
 * @brief io::xml::TrimXmlWhitespace (0x5918E0): the trim of an XML string value (see XmlWhitespace.hpp)
 * @details
 *   Function 0x5918E0 of S4_Main.exe (cdecl, one stack argument: the string; plain ret):
 *     0x58EAA0(text);   // leading characters of the set at 0x604CE0 removed
 *     0x58ED20(text);   // trailing characters removed
 *   Both callees are cdecl with one stack argument and clean nothing up themselves.
 */

#include "io/xml/XmlWhitespace.hpp"

namespace io {
namespace xml {

namespace {
/* the cdecl trims of the original (not ported; called by address) */
constexpr uintptr_t kTrimLeadingAddress = 0x0058EAA0u;
constexpr uintptr_t kTrimTrailingAddress = 0x0058ED20u;

using TrimStringFn = void(CC_CDECL *)(msvc6::MsvcString *text);
} // namespace

/* 0x5918E0 (cdecl, one stack argument: the string; plain ret) */
void TrimXmlWhitespace(msvc6::MsvcString *text)
{
    reinterpret_cast<TrimStringFn>(kTrimLeadingAddress)(text);
    reinterpret_cast<TrimStringFn>(kTrimTrailingAddress)(text);
}

/* 0x58ED20 (cdecl, one stack argument: the string; plain ret) */
void TrimXmlTrailingWhitespace(msvc6::MsvcString *text)
{
    reinterpret_cast<TrimStringFn>(kTrimTrailingAddress)(text);
}

} // namespace xml
} // namespace io

void CC_CDECL S4R_TrimXmlWhitespace(msvc6::MsvcString *text)
{
    io::xml::TrimXmlWhitespace(text);
    S4R_NO_TAIL_JUMP();
}
