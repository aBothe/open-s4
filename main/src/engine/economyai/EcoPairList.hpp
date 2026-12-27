/*
 * EcoPairList.hpp - a zero-terminated list of 8-byte (key, value) entries of EconomyAI.dll. The list ends at the first entry
 * whose key is 0. The class name is a guess (the owner of the list is not in this range).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPAIRLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPAIRLIST_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPairList {
public:
    struct Entry {
        uint32_t key;
        uint32_t value;
    };

    /* 0x1980D970 (stdcall, two arguments: the list and a pair; ret 8; returns bool in al).
     * True when an entry of the list has the same key and value as the pair. */
    static bool ContainsPair(const Entry *list, const Entry *pair);
};

static_assert(sizeof(EcoPairList::Entry) == 8, "EcoPairList::Entry size");

/* hook thunk of EcoPairList::ContainsPair (0x1980D970) */
bool CC_STDCALL S4R_EcoPairList_ContainsPair(const EcoPairList::Entry *list, const EcoPairList::Entry *pair);

} /* namespace engine::economyai */

#endif
