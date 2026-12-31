/* XmlHooks.cpp - see XmlHooks.hpp. Each body follows the listing instruction by instruction. */
#include "xml/XmlHooks.hpp"

namespace editor {
namespace xml {

/* 0x433300: mov eax,[esp+4]; dec dword ptr [eax+0x83c]; ret */
ParseXml *ParseXmlDecrementDepth(ParseXml *self)
{
    self->depth = self->depth - 1;
    return self;
}

/* 0x4343D0: second is compared with first; equal: both get value, else only first (eax = pair at the end) */
PointerPair *PointerPairSetFirst(PointerPair *pair, void *value)
{
    if (pair->second == pair->first) {
        pair->first = value;
        pair->second = value;
    } else {
        pair->first = value;
    }
    return pair;
}

/* 0x4343F0: mov eax,[esp+4]; mov [eax+0x28],ecx; mov [eax+0x2c],edx; ret */
ParseXml *ParseXmlSetRange(ParseXml *self, int32_t start, int32_t end)
{
    self->rangeStart = start;
    self->rangeEnd = end;
    return self;
}

/* 0x434410: mov ecx,[esp+4]; mov eax,[esp+8]; mov [ecx+0x30],eax; ret */
int32_t ParseXmlSetUnidentified30(ParseXml *self, int32_t value)
{
    self->unidentifiedAt0x30 = value;
    return value;
}

} // namespace xml
} // namespace editor
