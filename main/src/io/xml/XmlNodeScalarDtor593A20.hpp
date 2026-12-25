/*
 * XmlNodeScalarDtor593A20: the scalar deleting destructor of an XML node class whose name is not known (a guess; the owner
 * class is not identified: its vtable is written by a constructor that is not mapped here).
 *
 *   0x593A20 (thiscall, the flags in one stack argument; ret 4; returns this): the body 0x593A40 (thiscall, no arguments; plain
 *            ret; not rebuilt, called by its address), then operator delete when bit 0 of the flags is set.
 */
#ifndef S4R_IO_XML_XMLNODESCALARDTOR593A20_HPP
#define S4R_IO_XML_XMLNODESCALARDTOR593A20_HPP

#include "msvc6.h"

namespace io {
namespace xml {

/* thunk of 0x593A20: thiscall (this in ecx), one stack argument (the flags), ret 4; returns this */
void *CC_THISCALL S4R_XmlNodeScalarDtor593A20(void *self, uint32_t flags); /* 0x593A20; ret 4 */

} // namespace xml
} // namespace io

#endif
