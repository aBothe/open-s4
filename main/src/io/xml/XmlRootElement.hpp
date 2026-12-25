/*
 * XmlRootElement: the root element of a document in the XML reader (guess: the owner is the document object of 0x593850;
 * the name is a guess from the reader it runs).
 *
 *   0x58B0A0 ReadRoot (thiscall, the owner in ecx, one argument: the reader; ret 4; no result):
 *            node = ContentNode::ReadContentNode(reader, owner) (0x58D140, cdecl); a null node raises error 0x10 (0x58AA20).
 *            The node is stored in the owner's field at +0x50 and handed to the owner's list (0x58F8A0, thiscall, the owner
 *            in ecx, one argument: the node). The original's SEH frame only deletes an owned node, and the node is never
 *            owned when a call can throw (the owned flag is cleared before the push), so no unwind action is reproduced.
 */
#ifndef S4R_IO_XML_XMLROOTELEMENT_HPP
#define S4R_IO_XML_XMLROOTELEMENT_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class XmlRootElement {
public:
    /* 0x58B0A0 (thiscall, the owner in ecx, one argument: the reader; ret 4; no result) */
    static void ReadRoot(void *owner, TextLineReader *reader);
};

/* thunk of 0x58B0A0: thiscall (the owner in ecx), one stack argument (the reader), ret 4 */
void CC_THISCALL S4R_XmlRootElement_ReadRoot(void *owner, TextLineReader *reader); /* 0x58B0A0; ret 4 */

} // namespace xml
} // namespace io

#endif
