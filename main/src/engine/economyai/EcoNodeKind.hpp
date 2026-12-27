/*
 * EcoNodeKind.hpp - the kind numbers of EcoNode that the ported functions of EconomyAI.dll test (image base 0x19800000).
 * The names are guesses: nothing in the DLL names them, they are only the numbers the listing compares.
 */
#ifndef S4R_ECONOMYAI_ECONODEKIND_HPP
#define S4R_ECONOMYAI_ECONODEKIND_HPP

#include <stdint.h>

namespace engine::economyai {

enum EcoNodeKind : int32_t {
    EcoNodeKindSeven = 7,
    EcoNodeKindA = 0xA,
    EcoNodeKindB = 0xB,
    EcoNodeKindC = 0xC,
};

} /* namespace engine::economyai */

#endif
