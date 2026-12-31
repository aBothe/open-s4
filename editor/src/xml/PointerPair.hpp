/* PointerPair.hpp - two pointers that the code of ParseXML.cpp keeps as a head and a tail (guess from 0x4343D0). */
#ifndef S4E_XML_POINTER_PAIR_HPP
#define S4E_XML_POINTER_PAIR_HPP

namespace editor {
namespace xml {

struct PointerPair {
    void *first;
    void *second;
};

} // namespace xml
} // namespace editor

#endif
