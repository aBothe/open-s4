/* game/names/NameValueMapRegistryEntry.hpp - the registry entry that owns the name table (0xC bytes, made by CNameValueMap::Build;
 * the original vtable 0x5D6AD8, no RTTI). Layout: +0 the vptr, +4 the key (1, from the base), +8 the owner: the CNameValueMap
 * that Build fills. Its slot 0 (Shutdown) releases the table of NameValueMapHolder at shutdown. The name is a guess from its use. */
#ifndef S4R_NAMEVALUEMAPREGISTRYENTRY_HPP
#define S4R_NAMEVALUEMAPREGISTRYENTRY_HPP

#include <stddef.h>
#include "util/RegistryEntry.hpp"

namespace game::names {

class CNameValueMap;

class NameValueMapRegistryEntry final : public util::RegistryEntry {
public:
    /* the key is 1, as the original's constructor call passes */
    explicit NameValueMapRegistryEntry(CNameValueMap *tableOwner);

    /* 0x4963D0 (slot 0 of the original vtable 0x5D6AD8): releases the name table of NameValueMapHolder */
    void Shutdown() override;

    CNameValueMap *owner; /* +0x08 */
};

static_assert(sizeof(NameValueMapRegistryEntry) == 0xC, "NameValueMapRegistryEntry is 0xC bytes");
static_assert(offsetof(NameValueMapRegistryEntry, owner) == 0x08, "NameValueMapRegistryEntry::owner");

} /* namespace game::names */

#endif
