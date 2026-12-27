/* io/xml/XmlWhitespace.hpp - the whitespace trim of the XML reader's string values (namespace io::xml; a helper that no class owns).
 *
 * Ported here:
 *   0x5918E0 TrimXmlWhitespace (cdecl, one stack argument: the string, changed in place; plain ret): calls 0x58EAA0 and then 0x58ED20
 *            on the string. 0x58EAA0 removes the leading characters of the set at 0x604CE0 (find_first_not_of, guess from its loop),
 *            0x58ED20 the trailing ones (find_last_not_of). The set is " \t\r\n". Both helpers are not ported; they are called by address.
 */
#ifndef S4R_IO_XML_XMLWHITESPACE_HPP
#define S4R_IO_XML_XMLWHITESPACE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace io {
namespace xml {

/* 0x5918E0 (cdecl, one stack argument: the string; plain ret) */
void TrimXmlWhitespace(msvc6::MsvcString *text);

/* 0x58ED20 (cdecl, one stack argument: the string; plain ret): the trailing half of TrimXmlWhitespace, called by address */
void TrimXmlTrailingWhitespace(msvc6::MsvcString *text);

} // namespace xml
} // namespace io

/* hook thunk of io::xml::TrimXmlWhitespace (0x5918E0): cdecl, one stack argument, plain ret */
void CC_CDECL S4R_TrimXmlWhitespace(msvc6::MsvcString *text);

#endif
