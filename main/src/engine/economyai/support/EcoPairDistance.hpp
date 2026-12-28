/*
 * EcoPairDistance.hpp - the distance between two objects of EconomyAI.dll, with the second object kept (vtable 0x198161DC,
 * image base 0x19800000). Names are guesses: the constructor reads a packed position (two 16-bit halves, the high half signed)
 * from +0x44 of both objects, and the virtual slot 2 (0x19806D00) returns 1000 - distance.
 */
#ifndef S4R_ECONOMYAI_ECOPAIRDISTANCE_HPP
#define S4R_ECONOMYAI_ECOPAIRDISTANCE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPairDistance {
public:
    /* 0x19806C50 (thiscall, two arguments, ret 8; returns this): base constructor, then distance and the second object */
    EcoPairDistance *Construct(void *fromObject, void *toObject);
    /* 0x19806CD0 (thiscall, one argument, ret 4; returns this): steps down to the base vtable, frees the block if bit 0 is set */
    EcoPairDistance *DeletingDestructor(int32_t deleteFlags);
    /* 0x19806CF0 (thiscall, ret 0): stores the base vtable */
    void ResetToBaseVtable();
    /* 0x19806D00 (thiscall, ret 0; the result is in st0): slot 2 of the vtable, 1000 - distance */
    double RemainingScore() const;

    /* the packed position of an object of another class (its +0x44 dword), read by the constructor */
    static uint32_t PackedPositionOf(const void *object);
    /* the distance of the constructor from two packed positions: when the signs of the two differences differ it is their
     * absolute sum, otherwise the larger of the two absolute values */
    static int32_t DistanceBetweenPackedPositions(uint32_t fromPacked, uint32_t toPacked);

    /* the vtable of this class (slot 0 = 0x19806CD0, slot 1 = 0x19802CB0, slot 2 = 0x19806D00) */
    static constexpr uint32_t kVtable = 0x198161DCu;

    /* data members (public so the layout asserts below can check them) */
    uint32_t vtable;     /* +0x00 */
    uint32_t baseWord4;  /* +0x04 base record field */
    int32_t baseCount8;  /* +0x08 base record count */
    int32_t distance;    /* +0x0C */
    void *toObject;      /* +0x10 the second argument, kept as it is */
};

static_assert(offsetof(EcoPairDistance, vtable) == 0x00, "EcoPairDistance::vtable");
static_assert(offsetof(EcoPairDistance, baseWord4) == 0x04, "EcoPairDistance::baseWord4");
static_assert(offsetof(EcoPairDistance, baseCount8) == 0x08, "EcoPairDistance::baseCount8");
static_assert(offsetof(EcoPairDistance, distance) == 0x0C, "EcoPairDistance::distance");
static_assert(offsetof(EcoPairDistance, toObject) == 0x10, "EcoPairDistance::toObject");
static_assert(sizeof(EcoPairDistance) == 0x14, "EcoPairDistance size");

/* hook thunks: keep the calling convention and the ret N of each original entry */
EcoPairDistance *CC_THISCALL S4R_EcoPairDistance_Construct(EcoPairDistance *self, void *fromObject, void *toObject);
EcoPairDistance *CC_THISCALL S4R_EcoPairDistance_DeletingDestructor(EcoPairDistance *self, int32_t deleteFlags);
void CC_THISCALL S4R_EcoPairDistance_ResetToBaseVtable(EcoPairDistance *self);
double CC_THISCALL S4R_EcoPairDistance_RemainingScore(EcoPairDistance *self);

} /* namespace engine::economyai */

#endif
