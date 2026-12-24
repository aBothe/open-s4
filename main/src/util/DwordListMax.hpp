/* util/DwordListMax.hpp - the largest dword of a list (a guess: the list is a msvc6::Vector of dwords; the class that owns the list
   is not identified, so the helper has no class of its own). */
#ifndef S4R_UTIL_DWORDLISTMAX_HPP
#define S4R_UTIL_DWORDLISTMAX_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace util {

struct DwordListMax {
    /* 0x46B5E0 (cdecl, one argument: the list; ret 0): the largest dword of the list, compared unsigned; 0 for an empty list */
    static uint32_t Largest(const msvc6::Vector<uint32_t> *list);
};

} /* namespace util */

/* the hook entry (cdecl, ret 0) */
uint32_t CC_CDECL S4R_DwordListMax_Largest_46B5E0(const msvc6::Vector<uint32_t> *list); /* 0x46B5E0 (cdecl, ret 0) */

#endif
