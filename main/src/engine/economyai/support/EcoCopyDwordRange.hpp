/*
 * EcoCopyDwordRange.hpp - copies a range of dwords into an out buffer (a free helper of EconomyAI.dll that no class owns;
 * the name is a guess from its body: it is called by the list helpers of 0x19805630 and 0x198057F0).
 */
#ifndef S4R_ENGINE_ECONOMYAI_SUPPORT_ECOCOPYDWORDRANGE_HPP
#define S4R_ENGINE_ECONOMYAI_SUPPORT_ECOCOPYDWORDRANGE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x198051D0 (cdecl, three stack arguments: begin, end, out; plain ret; returns the out pointer after the last copied dword) */
int32_t *EcoCopyDwordRange(const int32_t *begin, const int32_t *end, int32_t *out);

/* hook thunk: original calling convention and ret (cdecl, plain ret) */
int32_t *CC_CDECL S4R_EcoCopyDwordRange(const int32_t *begin, const int32_t *end, int32_t *out);

} /* namespace engine::economyai */

#endif
