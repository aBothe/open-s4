/* util/RegistryEntry.hpp - the base of the objects that register themselves in the object registry of util::RegistryHolder
 * (see StaticRegistry.hpp). Layout: +0 the vptr, +4 the key given to the constructor. Its one virtual (slot 0) runs at shutdown
 * (RegistryHolder::ShutdownVector) and is pure here. The name is a guess: the original base has no RTTI (vtable 0x5D6AE0).
 * The derived class in use is game::names::NameValueMapRegistryEntry. The base has no virtual destructor: it would take slot 0. */
#ifndef S4R_UTIL_REGISTRYENTRY_HPP
#define S4R_UTIL_REGISTRYENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace util {

class RegistryEntry {
public:
    /* 0x495E60 (the original's constructor; thiscall, one stack argument, the key; ret 4): stores the key and adds this to the
     * registry vector (through S4R_RegistryHolder_Get). Called by the derived constructor. */
    explicit RegistryEntry(uint32_t entryKey);

    /* slot 0 of the original vtable; called by RegistryHolder::ShutdownVector for every entry, in its sorted order */
    virtual void Shutdown() = 0;

    uint32_t key; /* +0x04: the argument of the constructor */
};

static_assert(sizeof(RegistryEntry) == 8, "RegistryEntry is the vptr and the key");
static_assert(offsetof(RegistryEntry, key) == 0x04, "RegistryEntry::key");

}

#endif
