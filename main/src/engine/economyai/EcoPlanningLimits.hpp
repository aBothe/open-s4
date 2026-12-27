/*
 * EcoPlanningLimits.hpp - stores two default limits (500 and 400) through two out pointers. The class name is a guess: the
 * object of the first argument is not used, and the owner is not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPLANNINGLIMITS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPLANNINGLIMITS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPlanningLimits {
public:
    /* 0x1980E220 (stdcall, three arguments, the first not used; ret 0xC; returns bool in al).
     * Stores 500 to *first and 400 to *second, then returns false. Bug-free as listed; the upper bits of eax hold the
     * first pointer's value (the original's eax is not cleared, only al). */
    static bool StoreDefaults(void *owner, int32_t *first, int32_t *second);
};

/* hook thunk of EcoPlanningLimits::StoreDefaults (0x1980E220) */
bool CC_STDCALL S4R_EcoPlanningLimits_StoreDefaults(void *owner, int32_t *first, int32_t *second);

} /* namespace engine::economyai */

#endif
