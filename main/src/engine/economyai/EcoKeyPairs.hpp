/*
 * EcoKeyPairs.hpp - the copy of a table of (key, value) pairs in EconomyAI.dll (0x1980D910, stdcall, three arguments; ret 0xC). A
 * free function: no object of the DLL owns it. Its name is a guess from the listing.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKEYPAIRS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKEYPAIRS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x1980D910 (stdcall, three arguments: the destination, the source pairs, the count; ret 0xC; no result). Zero-fills count pairs
 * (8 bytes each) of the destination. When the first source key is not 0, pairs are copied one after the other up to the count; the
 * loop ends after a pair whose following key is 0. The key after the last copied pair is read, as the original reads it. */
void CopyKeyPairsUntilZeroKey(int32_t *destination, const int32_t *source, int32_t count);

/* hook thunk (defined in EcoKeyPairs.cpp) */
void CC_STDCALL S4R_CopyKeyPairsUntilZeroKey(int32_t *destination, const int32_t *source, int32_t count);

} /* namespace engine::economyai */

#endif
