/*
 * XmlDocumentFactory: creates a document object of the XML reader and hands it to the owner's list (guess: the names are
 * taken from the steps; the owner class is not identified).
 *
 *   0x593FD0 Create (thiscall, the owner in ecx, no stack arguments; plain ret; returns the document in eax):
 *            the document is allocated (0x58 bytes, operator new 0x5B0242) and constructed (0x593850, its eax is the document);
 *            a null allocation gives a null document. Then the owner's PushResultsTo (0x58F860, thiscall, the owner in ecx,
 *            one stack argument: the document) runs with the document as its target. The document is owned while that call
 *            runs: a throw deletes it through its slot 0 (OwnedNodePtr); the normal return keeps it.
 */
#ifndef S4R_IO_XML_XMLDOCUMENTFACTORY_HPP
#define S4R_IO_XML_XMLDOCUMENTFACTORY_HPP

#include "msvc6.h"

namespace io {
namespace xml {

class XmlDocumentFactory {
public:
    /* 0x593FD0 (thiscall, the owner in ecx; no stack arguments; returns the document, or null) */
    static void *Create(void *owner);
};

/* thunk of 0x593FD0: thiscall (the owner in ecx), no stack arguments, plain ret; the document in eax */
void *CC_THISCALL S4R_XmlDocumentFactory_Create(void *owner); /* 0x593FD0; ret */

} // namespace xml
} // namespace io

#endif
