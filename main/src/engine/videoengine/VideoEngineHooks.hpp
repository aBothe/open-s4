/*
 * VideoEngineHooks.hpp - installs the rebuilt exports of VideoEngine.dll (image base 0x19400000) over their original entries.
 */
#ifndef S4R_VIDEOENGINE_VIDEOENGINEHOOKS_HPP
#define S4R_VIDEOENGINE_VIDEOENGINEHOOKS_HPP

namespace engine {
namespace videoengine {

/* writes the hooks of kHooks into VideoEngine.dll when it is loaded at its preferred base and the expected bytes match */
void S4R_InstallVideoEngineHooks();

} /* namespace videoengine */
} /* namespace engine */

#endif
