#ifndef S4R_MSVC6_STRINGMAPNODE_HPP
#define S4R_MSVC6_STRINGMAPNODE_HPP

#include "msvc6/StringIntPair.hpp"

namespace msvc6 {

/* a node of std::map<std::string, int> */
struct StringMapNode {
    StringMapNode *left;    /* +0x00 */
    StringMapNode *parent;  /* +0x04 */
    StringMapNode *right;   /* +0x08 */
    StringIntPair  element; /* +0x0C */
    int            color;   /* +0x20: 1 black, 0 red */
};

static_assert(sizeof(StringMapNode) == 0x24, "msvc6::StringMapNode");

} /* namespace msvc6 */

#endif
