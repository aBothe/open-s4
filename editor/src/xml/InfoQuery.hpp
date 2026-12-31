/* InfoQuery.hpp - one value asked of an info XML file: the path to it and the text found there. */
#ifndef S4E_XML_INFO_QUERY_HPP
#define S4E_XML_INFO_QUERY_HPP

#include <stdint.h>

namespace editor {
namespace xml {

struct InfoQuery {
    /* element names separated by '/'; a segment "name=value" also asks for that text as the element's first attribute */
    char path[0x200];
    char value[0x200]; /* empty when the file has no such element */
};

static_assert(sizeof(InfoQuery) == 0x400, "InfoQuery is one 0x400 byte slot of the original's buffers");

} // namespace xml
} // namespace editor

#endif
