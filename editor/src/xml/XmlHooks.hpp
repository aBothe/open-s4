/* XmlHooks.hpp - replacements of the field writers of ParseXML.cpp that touch no expat parser. Every function returns
 * what the original leaves in eax, so callers that read eax see the same value. */
#ifndef S4E_XML_XML_HOOKS_HPP
#define S4E_XML_XML_HOOKS_HPP

#include <stdint.h>

#include "xml/ParseXml.hpp"
#include "xml/PointerPair.hpp"

namespace editor {
namespace xml {

/* 0x433300, cdecl (ParseXml *): decrements depth. Returns the object (eax). */
ParseXml *ParseXmlDecrementDepth(ParseXml *self);

/* 0x4343D0, cdecl (PointerPair *, void *): sets first; when first and second were equal, sets both. Returns the pair. */
PointerPair *PointerPairSetFirst(PointerPair *pair, void *value);

/* 0x4343F0, cdecl (ParseXml *, int32, int32): sets rangeStart and rangeEnd. Returns the object (eax). */
ParseXml *ParseXmlSetRange(ParseXml *self, int32_t start, int32_t end);

/* 0x434410, cdecl (ParseXml *, int32): sets unidentifiedAt0x30. Returns the value (eax). */
int32_t ParseXmlSetUnidentified30(ParseXml *self, int32_t value);

} // namespace xml
} // namespace editor

#endif
