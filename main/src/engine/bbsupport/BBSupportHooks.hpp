/*
 * BBSupportHooks.hpp - installs the rebuilt functions of BB_Support.dll (image base 0x18000000) over their original entries.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTHOOKS_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTHOOKS_HPP

namespace engine {
namespace bbsupport {

/* writes the hooks of kHooks into BB_Support.dll when it is loaded at its preferred base and the expected bytes match */
void S4R_InstallBBSupportHooks();

} /* namespace bbsupport */
} /* namespace engine */

#endif
