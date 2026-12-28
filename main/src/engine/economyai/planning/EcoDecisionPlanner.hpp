/*
 * EcoDecisionPlanner.hpp - the main class of EconomyAI.dll with the 11-slot vtable 0x19816298. The class name is a guess (it
 * scores items and classifies kinds for the planner). It is not called EcoSectorAi because another port of this DLL already
 * uses that name for a different object. Its constructor 0x19811490 and slot 3 (0x198115A0) are not in this port and stay
 * original. Only the layout the ported functions touch is mapped: the vptr at +0x00 and the four fields at +0x3C..+0x48.
 */
#ifndef S4R_ECONOMYAI_ECODECISIONPLANNER_HPP
#define S4R_ECONOMYAI_ECODECISIONPLANNER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoDecisionPlanner {
public:
    /* 0x19813A70 (thiscall, one argument: an item pointer; ret 4; returns 500 in eax). Guess: a fixed score per item. */
    int32_t FixedItemScore(const void *item) const;

    /* 0x19813A20 (thiscall, three arguments: items, count, out index; ret 0xC; returns the best score).
     * Items are 0x4C bytes apart. Each item's score comes from FixedItemScore; the first item with the highest score
     * (strictly greater than the running best, starting at 0) writes its index to *bestIndex. */
    int32_t BestItemScore(const void *items, int32_t count, int32_t *bestIndex) const;

    /* 0x19813A80 (slot 9; thiscall, two arguments, the second unused; ret 8; returns 2 for kinds 4, 5 and 8, else 0). */
    int32_t ClassifyKindFourFiveEight(int32_t kind, int32_t unused) const;

    /* 0x19813C90 (slot 2; thiscall, two arguments, the second unused; ret 8; returns 2 for kind 2, else 1). */
    int32_t ClassifyKindTwoOrOne(int32_t kind, int32_t unused) const;

    /* 0x198130B0 (thiscall, no arguments; ret 0). Sets the byte at +0x3C, then zeroes the three dwords at +0x40..+0x48.
     * bug of the original kept: the byte is the high byte of this (the original pushes ecx and reads that stack slot back
     * instead of storing a value), not a state value. */
    void ResetState();

    /* data members that the functions above use (layout asserts below) */
    uint32_t vtable;                              /* +0x00: 0x19816298 once the constructor has run */
    uint8_t unmappedBeforeStateByte[0x3C - 0x04]; /* +0x04..+0x3B: not mapped by this port */
    uint8_t stateByte;                            /* +0x3C: written by ResetState (the value is the high byte of this) */
    uint8_t unmappedBeforeCounterA[0x40 - 0x3D];  /* +0x3D..+0x3F: not mapped by this port */
    uint32_t counterA;                            /* +0x40: zeroed by ResetState; meaning not known */
    uint32_t counterB;                            /* +0x44: zeroed by ResetState; meaning not known */
    uint32_t counterC;                            /* +0x48: zeroed by ResetState; meaning not known */
};

static_assert(offsetof(EcoDecisionPlanner, vtable) == 0x00, "EcoDecisionPlanner::vtable");
static_assert(offsetof(EcoDecisionPlanner, stateByte) == 0x3C, "EcoDecisionPlanner::stateByte");
static_assert(offsetof(EcoDecisionPlanner, counterA) == 0x40, "EcoDecisionPlanner::counterA");
static_assert(offsetof(EcoDecisionPlanner, counterB) == 0x44, "EcoDecisionPlanner::counterB");
static_assert(offsetof(EcoDecisionPlanner, counterC) == 0x48, "EcoDecisionPlanner::counterC");

/* thunks: the original calling convention and ret N of each entry, defined in EcoDecisionPlanner.cpp */
int32_t CC_THISCALL S4R_EcoDecisionPlanner_FixedItemScore(EcoDecisionPlanner *self, const void *item);
int32_t CC_THISCALL S4R_EcoDecisionPlanner_BestItemScore(EcoDecisionPlanner *self, const void *items, int32_t count, int32_t *bestIndex);
int32_t CC_THISCALL S4R_EcoDecisionPlanner_ClassifyKindFourFiveEight(EcoDecisionPlanner *self, int32_t kind, int32_t unused);
int32_t CC_THISCALL S4R_EcoDecisionPlanner_ClassifyKindTwoOrOne(EcoDecisionPlanner *self, int32_t kind, int32_t unused);
void CC_THISCALL S4R_EcoDecisionPlanner_ResetState(EcoDecisionPlanner *self);

} /* namespace economyai */
} /* namespace engine */

#endif
