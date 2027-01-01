/**
 * @file DwordListMax.cpp
 * @brief util::DwordListMax (DwordListMax.hpp): the largest dword of a list.
 */
#include "msvc6.h"
#include "util/DwordListMax.hpp"

namespace util {

/* 0x46B5E0 (cdecl, one argument: the list; ret 0): the loop of the original starts at 0 and takes each dword that is above the
   running value (unsigned), over the elements from first to last. */
uint32_t DwordListMax::Largest(const msvc6::Vector<uint32_t> *list)
{
    uint32_t best = 0;
    const unsigned count = list->Size();
    for (unsigned i = 0; i < count; ++i) {
        if (list->first[i] > best)
            best = list->first[i];
    }
    return best;
}

} /* namespace util */

uint32_t CC_CDECL S4R_DwordListMax_Largest_46B5E0(const msvc6::Vector<uint32_t> *list)
{
    const uint32_t best = util::DwordListMax::Largest(list);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return best;
}
