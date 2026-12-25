/* util/RegistryEntry.hpp - an object that registers itself in the object registry of util::RegistryHolder (see StaticRegistry.hpp).
 * The class name is a guess (no RTTI was found for the vtable 0x5D6AE0): the layout is the vptr (+0) and one key dword (+4). */
#ifndef S4R_UTIL_REGISTRYENTRY_HPP
#define S4R_UTIL_REGISTRYENTRY_HPP

#include "msvc6.h"

namespace util {

struct RegistryEntry {
    const void *vtable; /* +0x00: the vptr 0x005D6AE0 */
    uint32_t    key;    /* +0x04: the argument of the constructor */

    static_assert(sizeof(void *) == 4, "RegistryEntry is for the 32-bit game");
};

static_assert(__builtin_offsetof(RegistryEntry, key) == 0x04, "RegistryEntry::key");

}

/* 0x495E60 (thiscall, one stack argument, the key; ret 4; returns this): the constructor. Stores the vptr and the key, then adds
 * this to the registry vector (RegistryHolder::vec, through S4R_RegistryHolder_Get). */
util::RegistryEntry *CC_THISCALL S4R_RegistryEntry_Ctor_495E60(util::RegistryEntry *self, uint32_t key);

#endif
