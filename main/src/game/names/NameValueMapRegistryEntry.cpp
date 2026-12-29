/* game/names/NameValueMapRegistryEntry.cpp - the registry entry of the name table (vtable 0x5D6AD8, slot 0 at 0x4963D0). */
#include "game/names/NameValueMapRegistryEntry.hpp"
#include "game/names/NameValueMapHolder.hpp"

namespace game::names {

NameValueMapRegistryEntry::NameValueMapRegistryEntry(CNameValueMap *tableOwner) : util::RegistryEntry(1u), owner(tableOwner)
{
}

/* 0x4963D0: the holder's ReleaseTable does not read this object (the owner stays as it is) */
void NameValueMapRegistryEntry::Shutdown()
{
    NameValueMapHolder::ReleaseTable();
}

} /* namespace game::names */
