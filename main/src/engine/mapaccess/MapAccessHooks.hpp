/*
 * MapAccessHooks.hpp - installs the rebuilt functions of MapAccess.dll (image base 0x19C00000) over their original entries.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSHOOKS_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSHOOKS_HPP

namespace engine {
namespace mapaccess {

/* writes the hooks of kHooks into MapAccess.dll when it is loaded at its preferred base and the expected bytes match */
void S4R_InstallMapAccessHooks();

} /* namespace mapaccess */
} /* namespace engine */

#endif
