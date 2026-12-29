/* config/ConfigTableEntry.hpp - one row of a configuration table passed to CConfigManager::RegisterTable (0x598020): 8 bytes,
 * the value first, then the key's name (a C string). */
#ifndef S4R_CONFIG_CONFIGTABLEENTRY_HPP
#define S4R_CONFIG_CONFIGTABLEENTRY_HPP

#include <stdint.h>
#include <stddef.h>

namespace config {

struct ConfigTableEntry {
    int32_t     value; /* +0x00: the value stored in the key's node */
    const char *name;  /* +0x04: the key's name */
};

static_assert(sizeof(ConfigTableEntry) == 0x08, "ConfigTableEntry is 8 bytes");
static_assert(offsetof(ConfigTableEntry, name) == 0x04, "ConfigTableEntry::name");

} /* namespace config */

#endif
