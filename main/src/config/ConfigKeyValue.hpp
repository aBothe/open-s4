/* config/ConfigKeyValue.hpp - the std::pair<std::string, int> that the map insert 0x496450 takes as its key (0x14 bytes): the key
 * string, then the int. RegisterTable passes a pair with value 0; the node's value is set afterwards. */
#ifndef S4R_CONFIG_CONFIGKEYVALUE_HPP
#define S4R_CONFIG_CONFIGKEYVALUE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace config {

struct ConfigKeyValue {
    msvc6::MsvcString key; /* +0x00: the key's name (a copy) */
    int32_t           value; /* +0x10 */
};

static_assert(sizeof(ConfigKeyValue) == 0x14, "ConfigKeyValue is 0x14 bytes");
static_assert(offsetof(ConfigKeyValue, value) == 0x10, "ConfigKeyValue::value");

} /* namespace config */

#endif
