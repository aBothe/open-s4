/* EditingRandomSequence.cpp - 0x428610 (NextBit) and 0x4285D0 (NextBelow), both cdecl. The state lives in the editor's
 * globals, which original code also uses (StartTickMeasurement), so it is accessed through OriginalGlobal. */
#include "editing/EditingRandomSequence.hpp"

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kSeedAddress = 0x48ED50;
constexpr uintptr_t kDrawCountAddress = 0x48ED54;
constexpr uint32_t kMultiplier = 0x6C078965;

} // namespace

uint32_t &RandomSequence::Seed() { return OriginalGlobal<uint32_t>(kSeedAddress); }

uint32_t &RandomSequence::DrawCount() { return OriginalGlobal<uint32_t>(kDrawCountAddress); }

/* the original counts the draw first, then advances the seed (seed * multiplier + 1, wrapping) */
uint32_t RandomSequence::Advance() {
    ++DrawCount();
    Seed() = Seed() * kMultiplier + 1;
    return Seed();
}

int32_t RandomSequence::NextBit() { return static_cast<int32_t>((Advance() >> 16) & 1); }

uint32_t RandomSequence::NextBelow(uint32_t bound) {
    if (bound == 0)
        bound = 1;
    return (Advance() >> 16) % bound;
}

int32_t CC_CDECL S4R_RandomSequence_NextBit() { return RandomSequence::NextBit(); }

uint32_t CC_CDECL S4R_RandomSequence_NextBelow(uint32_t bound) { return RandomSequence::NextBelow(bound); }

} // namespace editing
} // namespace editor
