/* util/SUShortVector.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_SUSHORTVECTOR_HPP
#define S4R_SUSHORTVECTOR_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

/* std::vector<unsigned short> of the eco sectors: the VC6 layout and the growth of msvc6::Vector<T> (PushBack and
   InsertN are the generic ones) */
namespace util {
using SUShortVector = msvc6::Vector<uint16_t>;
}

#endif
