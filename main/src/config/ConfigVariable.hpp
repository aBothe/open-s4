/* config/ConfigVariable.hpp - ConfigVariable: the names of the integer configuration variables, <section>_<key> */
#ifndef S4R_CONFIGVARIABLE_HPP
#define S4R_CONFIGVARIABLE_HPP

#include <stdint.h>

namespace config {

enum class ConfigVariable : uint32_t {
#define CONFIG_VAR(n, thunk, bytes, name, section, key, def) name,
#include "config/configvars.inc"
#undef CONFIG_VAR
    Count
};

} // namespace config

#endif
