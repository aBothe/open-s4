/* RandomMapSetupConstruct.cpp - 0x4248A0 (thiscall, ret 0; eax = this). The listing: push esi; mov esi, ecx; call 0x4248B0
 * (Reset, ported as RandomMapSetup::Reset); mov eax, esi; pop esi; ret. */
#include "mapsupport/RandomMapSetupConstruct.hpp"

namespace editor {
namespace mapsupport {

RandomMapSetup *CC_THISCALL S4R_RandomMapSetup_Construct(RandomMapSetup *self) {
    self->Reset();
    return self;
}

} // namespace mapsupport
} // namespace editor
