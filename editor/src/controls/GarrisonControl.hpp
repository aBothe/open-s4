/* GarrisonControl.hpp - control ids of dialogs 144, 237, 238 and 268 ("Besatzung des Gebaeudes" in LngSat01.dll). The
 * nine counts (edit) and their up-down controls follow the footprint's order. */
#pragma once

namespace editor {

enum GarrisonControl : int {
    MinimumGarrison = 3,
    MaximumGarrison = 4,
    Spin1 = 0x4FF,
    Count1 = 0x500,
    Count2 = 0x501,
    Spin2 = 0x502,
    Count3 = 0x503,
    Spin3 = 0x504,
    Count4 = 0x505,
    Spin4 = 0x506,
    Count5 = 0x507,
    Spin5 = 0x508,
    Count6 = 0x509,
    Spin6 = 0x50A,
    Count7 = 0x50B,
    Spin7 = 0x50C,
    Count8 = 0x50D,
    Spin8 = 0x50E,
    Count9 = 0x50F,
    Spin9 = 0x510,
};

} // namespace editor
