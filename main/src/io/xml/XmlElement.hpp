/* io/xml/XmlElement.hpp - the element node of the XML reader (namespace io::xml; GUESS from the DOM node type 1, ELEMENT_NODE).
 *
 * Derived from XmlNode. Only its kind check is ported: the slot 3 of the vtable 0x604D94 (the class's own vtable is not
 * mapped, the constructors are not ported). The class is a guess until the constructors show the real name.
 *
 * Ported here:
 *   0x591900 IsKind (slot 3 of vtable 0x604D94; thiscall, one stack argument: the kind; ret 4): kind == 1 (ELEMENT_NODE).
 *            The original's other path calls 0x58F100, which only returns false.
 */
#ifndef S4R_IO_XML_XMLELEMENT_HPP
#define S4R_IO_XML_XMLELEMENT_HPP

#include "msvc6.h"
#include "io/xml/XmlNode.hpp"

namespace io {
namespace xml {

class XmlElement : public XmlNode {
public:
    /* 0x591900 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 1 */
    static bool IsKind(uint32_t kind);
};

/* thunk: the original calling convention (this in ecx, the kind as the one stack argument; ret 4) */
bool CC_THISCALL S4R_XmlElement_IsKind(XmlElement *self, uint32_t kind); /* 0x591900; ret 4 */

} // namespace xml
} // namespace io

#endif
