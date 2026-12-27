/* AdvXmlBridge.h - the plain C interface to AdvXMLParser 1.1.4 (dependencies\advxmlparser-1.1.4). The library and
   AdvXmlBridge.cpp beside it are built for x86-windows-gnu with libc++; the game code is built for the MSVC ABI without a
   C++ standard library. So only pointers and integers cross, all calls are cdecl, and no exception leaves the bridge.

   Lookups never return null for a missing child: they return the library's empty element, whose text is "" and which has
   no children (the original's "empty token"). AdvXml_Exists tells the two apart. Returned strings live as long as the
   document. */
#ifndef S4R_ADVXMLBRIDGE_H
#define S4R_ADVXMLBRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AdvXmlDocument AdvXmlDocument;
typedef struct AdvXmlElement AdvXmlElement;

/* parses the buffer; returns null on any parse error (errorLine, when given: the line of the error, 0 on success, -1 for an
   error without a line) */
AdvXmlDocument *AdvXml_Parse(const char *data, int size, int *errorLine);
void AdvXml_Free(AdvXmlDocument *document);
const AdvXmlElement *AdvXml_Root(AdvXmlDocument *document);
/* the index-th child element of any name; null when there is none (ends a loop) */
const AdvXmlElement *AdvXml_ChildAt(const AdvXmlElement *element, int index);
/* the index-th child element with the name; the empty element when there is none */
const AdvXmlElement *AdvXml_Child(const AdvXmlElement *element, const char *name, int index);
int AdvXml_Exists(const AdvXmlElement *element);
const char *AdvXml_Name(AdvXmlDocument *document, const AdvXmlElement *element);
/* the element's text, as the library's Element::GetValue gives it */
const char *AdvXml_Text(AdvXmlDocument *document, const AdvXmlElement *element);
/* the attribute's value; "" when the element has no such attribute */
const char *AdvXml_Attribute(AdvXmlDocument *document, const AdvXmlElement *element, const char *name);

#ifdef __cplusplus
}
#endif

#endif
