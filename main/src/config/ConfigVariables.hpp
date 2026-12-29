/* config/ConfigVariables.hpp - ConfigVariables: the storage of the integer configuration variables (in the original each one
   is a global of its own). The objects are constructed by their start-up entries (CConfigVar.cpp). */
#ifndef S4R_CONFIGVARIABLES_HPP
#define S4R_CONFIGVARIABLES_HPP

#include "config/CConfigVar.hpp"
#include "config/ConfigVariable.hpp"

namespace config {

class ConfigVariables {
public:
    static CStaticConfigVarInt &At(ConfigVariable variable)
    {
        return reinterpret_cast<CStaticConfigVarInt *>(storage_)[static_cast<uint32_t>(variable)];
    }
    /* what the game reads and writes */
    static int &Value(ConfigVariable variable) { return At(variable).m_value; }

private:
    static_assert(sizeof(CStaticConfigVarInt) == 0x0C, "CStaticConfigVarInt is 12 bytes");
    alignas(4) static inline uint8_t storage_[sizeof(CStaticConfigVarInt) * static_cast<uint32_t>(ConfigVariable::Count)] = {};
};

} // namespace config

#endif
