/* util/SUShortVector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SUSHORTVECTOR_HPP
#define S4R_SUSHORTVECTOR_HPP

#include "msvc6.h"

/* SUShortVector.cpp */

/* std::vector<unsigned short> (VC6: allocator byte, first, last, end) */
namespace util {
struct SUShortVector {
    void     *alloc;
    uint16_t *first, *last, *end;
    unsigned  Size() const { return first ? (unsigned)(last - first) : 0; }
    void      PushBack(uint16_t value);
};
}


#endif
