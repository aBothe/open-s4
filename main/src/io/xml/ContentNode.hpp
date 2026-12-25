/*
 * ContentNode: a content node read by the element content loop (guess; the owner class is not known).
 *
 *   0x58D140 (cdecl, two arguments: the reader and a pointer-sized value; ret; the node in eax; guess: ReadContentNode):
 *            the node comes from 0x58D1D0 (cdecl: the reader, a byte flag that the callee sets, the value); null is returned
 *            at once. Else the node is owned (OwnedNodePtr) while ContentText::ReadContentText (0x58D470) runs on it, unless
 *            the flag is set; the node is handed back when that succeeds, and deleted when a throw leaves.
 */
#ifndef S4R_IO_XML_CONTENTNODE_HPP
#define S4R_IO_XML_CONTENTNODE_HPP

#include "msvc6.h"
#include "io/TextLineReader.hpp"

namespace io {
namespace xml {

class ContentNode {
public:
    /* 0x58D140 (cdecl: the reader, the value; returns the node or null in eax) */
    static void *ReadContentNode(TextLineReader *reader, void *value);
};

/* the thunk of 0x58D140: cdecl, two arguments (the reader, the value), the node in eax */
void *CC_CDECL S4R_ContentNode_ReadContentNode(TextLineReader *reader, void *value);

} // namespace xml
} // namespace io

#endif
