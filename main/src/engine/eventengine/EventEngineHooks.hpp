/*
 * EventEngineHooks.hpp - installs the rebuilt functions of EventEngine.dll (image base 0x18400000) over their original entries.
 */
#ifndef S4R_EVENTENGINE_EVENTENGINEHOOKS_HPP
#define S4R_EVENTENGINE_EVENTENGINEHOOKS_HPP

namespace engine {
namespace eventengine {

/* writes the hooks of kHooks into EventEngine.dll when it is loaded at its preferred base and the expected bytes match */
void S4R_InstallEventEngineHooks();

} /* namespace eventengine */
} /* namespace engine */

#endif
