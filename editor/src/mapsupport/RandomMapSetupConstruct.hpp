/* RandomMapSetupConstruct.hpp - 0x4248A0, the constructor part of the random map setup object (0x485580, and the edited
 * copy at 0x46ACA8 that PartySettingsDialog constructs). Not a member: RandomMapSetup.hpp is shared with the original code.
 */
#ifndef S4E_MAPSUPPORT_RANDOMMAPSETUPCONSTRUCT_HPP
#define S4E_MAPSUPPORT_RANDOMMAPSETUPCONSTRUCT_HPP

#include "mapsupport/RandomMapSetup.hpp"

namespace editor {
namespace mapsupport {

/* 0x4248A0 (thiscall, no arguments; ret 0; eax = this): calls Reset, then returns the object itself */
RandomMapSetup *CC_THISCALL S4R_RandomMapSetup_Construct(RandomMapSetup *self);

} // namespace mapsupport
} // namespace editor

#endif
