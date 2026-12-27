/* io/xml/XmlRunTimeName.hpp - the C string that the XML start-up code builds its temporary names from (namespace io::xml).
 *
 * The original runs strlen on the address 0x6829C4 at every call (XmlTypeTokens.cpp, XmlFlaggedNamedNode.cpp). The file image holds
 * zeros there, so the content is the game's run-time value, and it is read at each call, not copied at start-up.
 */
#ifndef S4R_IO_XML_XMLRUNTIMENAME_HPP
#define S4R_IO_XML_XMLRUNTIMENAME_HPP

#include "msvc6.h"

namespace io {
namespace xml {

/* the address of the C string (an original global, filled by the game) */
constexpr uintptr_t kRunTimeNameAddr = 0x006829C4u;

/* the run-time C string, read at the time of the call */
inline const char *RunTimeName()
{
    return reinterpret_cast<const char *>(kRunTimeNameAddr);
}

} // namespace xml
} // namespace io

#endif
