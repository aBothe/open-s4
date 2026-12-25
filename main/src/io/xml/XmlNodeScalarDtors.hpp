/*
 * XmlNodeScalarDtors: the scalar deleting destructors of three XML node classes whose names are not known yet (guesses; the
 * functions are named after their addresses). The owner classes are not identified: their vtables are written by constructors
 * that are not mapped here.
 *
 *   0x590890 and 0x590BC0: the body is a jump to XmlNode::DestroyBase (0x5908B0 and 0x590DA0 jump to 0x58F0B0); then operator
 *            delete when bit 0 of the flags is set. Both return this.
 *   0x590DB0: calls the body 0x590BE0 (a function of the original, not rebuilt yet, called by its address), then deletes the
 *            object when bit 0 of the flags is set. Returns this.
 */
#ifndef S4R_IO_XML_XMLNODESCALARDTORS_HPP
#define S4R_IO_XML_XMLNODESCALARDTORS_HPP

#include "msvc6.h"
#include "io/xml/XmlNode.hpp"

/* thunks: thiscall (this in ecx), one stack argument (the flags), ret 4; return this */
io::xml::XmlNode *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590890(io::xml::XmlNode *self, uint32_t flags); /* 0x590890 */
io::xml::XmlNode *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590BC0(io::xml::XmlNode *self, uint32_t flags); /* 0x590BC0 */
void *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590DB0(void *self, uint32_t flags);                         /* 0x590DB0 */

#endif
