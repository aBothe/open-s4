/* ParseXml.hpp - the state object of ParseXML.cpp, the editor's wrapper around the expat parser (the source name is
 * in S4Editor.exe at 0x4630EC). Only the fields the ported functions write are named; the rest stays as padding until
 * it is identified from the listing. */
#ifndef S4E_XML_PARSE_XML_HPP
#define S4E_XML_PARSE_XML_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace xml {

struct ParseXml {
    uint8_t unidentifiedHead[0x28];
    int32_t rangeStart;          /* +0x28, guess: first of two values set by ParseXmlSetRange (0x4343F0) */
    int32_t rangeEnd;            /* +0x2C, guess: second of the two values */
    int32_t unidentifiedAt0x30;  /* +0x30, set by ParseXmlSetUnidentified30 (0x434410) */
    uint8_t unidentifiedMiddle[0x83C - 0x34];
    int32_t depth;               /* +0x83C, nesting counter: incremented in 0x432D30, decremented in 0x433300 */
};

static_assert(offsetof(ParseXml, rangeStart) == 0x28, "ParseXml::rangeStart must lie at +0x28");
static_assert(offsetof(ParseXml, rangeEnd) == 0x2C, "ParseXml::rangeEnd must lie at +0x2C");
static_assert(offsetof(ParseXml, unidentifiedAt0x30) == 0x30, "ParseXml::unidentifiedAt0x30 must lie at +0x30");
static_assert(offsetof(ParseXml, depth) == 0x83C, "ParseXml::depth must lie at +0x83C");

} // namespace xml
} // namespace editor

#endif
