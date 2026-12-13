/**
 * @file CEcoSector_Dtor.cpp
 * @brief CEcoSector
 * @details
 *   `src/game/ecosector/CEcoSector_Dtor.cpp` (with `CEcoSector_Dtor.hpp`)
 *   `~CEcoSector` (0x497EA0): the vtable, the sector's arrays freed in the original's order, and the calls of the parts' destructors (0x49E120, 0x49E780, 0x49E770, 0x49E760, 0x49E210, 0x476D10 stay original)
 */

/*
 * game/CEcoSector_Dtor.cpp - ~CEcoSector (0x497EA0, thiscall, no arguments; ret 0), the body of the destructor
 * of CEcoSector (CEcoSector.hpp). It sets the CEcoSector vtable, releases the game's arrays of the sector and
 * calls the destructors of the parts it owns, in the original's order.
 *
 * The original runs under an SEH frame (handler 0x5B5E56) whose unwind states name the members; the rebuild does
 * not reproduce it, since nothing in the destructor throws (and the rebuilt code is compiled without exceptions).
 *
 * Not rebuilt (called at their original addresses, see the boundary below): the element destruction of the arrays
 * at +0x1C8, +0x1B8 and +0x1A8 (0x49E780, 0x49E770, 0x49E760), the member at +0x230 = sub+4 (0x49E120), and the
 * releases of the arrays at +0x198 and +0x188 (0x49E210, 0x476D10). Their semantics are not verified.
 */
#include "s4.h"
#include "game/ecosector/CEcoSector_Dtor.hpp"

namespace game::ecosector {

/* One of the sector's arrays: a tag byte, then begin, end and capacity. The element size and the tag's meaning
   are not verified; the destructor only reads and clears begin, end and capacity. */
struct S4R_EcoVector {
    uint8_t  tag;      /* +0 */
    uint8_t  pad1[3];
    uint32_t begin;    /* +4 */
    uint32_t end;      /* +8 */
    uint32_t capacity; /* +0xC */
};
static_assert(sizeof(S4R_EcoVector) == 0x10, "S4R_EcoVector size");
static_assert(offsetof(S4R_EcoVector, begin) == 0x4, "S4R_EcoVector layout");
static_assert(offsetof(S4R_EcoVector, end) == 0x8, "S4R_EcoVector layout");
static_assert(offsetof(S4R_EcoVector, capacity) == 0xC, "S4R_EcoVector layout");

/* The fields of CEcoSector that the destructor touches, at their original offsets (0x497EA0). */
struct S4R_EcoSectorDtorLayout {
    uint32_t      vtbl;                    /* +0x000: CEcoSector (0x5D6BBC) */
    uint8_t       pad004[0x00C - 0x004];
    uint32_t      dtorMarker;              /* +0x00C: set to -1 first; meaning not verified */
    uint8_t       pad010[0x188 - 0x010];
    S4R_EcoVector v188;                    /* +0x188: released by 0x476D10 */
    S4R_EcoVector v198;                    /* +0x198: released by 0x49E210 */
    S4R_EcoVector v1A8;                    /* +0x1A8: elements by 0x49E760, then freed */
    S4R_EcoVector v1B8;                    /* +0x1B8: elements by 0x49E770, then freed */
    S4R_EcoVector v1C8;                    /* +0x1C8: elements by 0x49E780, then freed */
    /* +0x22C: the CBuildingSupplyPriority sub-object (0x488090, 0x14 bytes). +0x230 is its member at sub+4: the
     * destructor passes this+0x230 in ecx (0x497F73, lea ecx,[esi+0x230]) to 0x49E120, so there is no separate
     * sub-object at +0x230 (see CEcoSector_Ctor.cpp). */
    uint8_t       pad1D8[0x364 - 0x1D8];
    S4R_EcoVector v364;                    /* +0x364 */
    S4R_EcoVector v374;                    /* +0x374 */
    uint8_t       pad384[0x388 - 0x384];
    S4R_EcoVector v388;                    /* +0x388 */
    S4R_EcoVector v398;                    /* +0x398 */
    S4R_EcoVector v3A8;                    /* +0x3A8 */
};
static_assert(offsetof(S4R_EcoSectorDtorLayout, vtbl) == 0x000, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, dtorMarker) == 0x00C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v188) == 0x188, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v198) == 0x198, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v1A8) == 0x1A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v1B8) == 0x1B8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v1C8) == 0x1C8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v364) == 0x364, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v374) == 0x374, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v388) == 0x388, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v398) == 0x398, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, v3A8) == 0x3A8, "CEcoSector layout");

/* the CEcoSector vtable (RTTI) */
#define S4R_CEcoSector_VTBL 0x005D6BBCu

/* boundary: original helpers, called at their addresses (thiscall; the range helpers take (first, last)) */
#define S4R_EcoSector_SubDtor      ((void (CC_THISCALL *)(void *))0x0049E120)
#define S4R_EcoSector_DtorElems1C8 ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x0049E780)
#define S4R_EcoSector_DtorElems1B8 ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x0049E770)
#define S4R_EcoSector_DtorElems1A8 ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x0049E760)
#define S4R_EcoSector_Release198   ((void (CC_THISCALL *)(void *))0x0049E210)
#define S4R_EcoSector_Release188   ((void (CC_THISCALL *)(void *))0x00476D10)

/* release the array's storage (game_delete at 0x5AFEF6) and clear its three pointers */
static void S4R_EcoVectorFree(S4R_EcoVector *v)
{
    game_delete((void *)(uintptr_t)v->begin);
    v->begin    = 0;
    v->end      = 0;
    v->capacity = 0;
}

} /* namespace game */

/* 0x497EA0 (thiscall, no arguments; ret 0): ~CEcoSector */
void CC_THISCALL S4R_CEcoSector_Destruct(void *self)
{
    using game::ecosector::S4R_EcoSectorDtorLayout;
    using game::ecosector::S4R_EcoVectorFree;
    S4R_EcoSectorDtorLayout *s = (S4R_EcoSectorDtorLayout *)self;

    s->vtbl       = S4R_CEcoSector_VTBL;
    s->dtorMarker = 0xFFFFFFFFu;

    S4R_EcoVectorFree(&s->v3A8);
    S4R_EcoVectorFree(&s->v398);
    S4R_EcoVectorFree(&s->v388);
    S4R_EcoVectorFree(&s->v374);
    S4R_EcoVectorFree(&s->v364);

    S4R_EcoSector_SubDtor((uint8_t *)self + 0x230);

    S4R_EcoSector_DtorElems1C8(&s->v1C8, s->v1C8.begin, s->v1C8.end);
    S4R_EcoVectorFree(&s->v1C8);

    S4R_EcoSector_DtorElems1B8(&s->v1B8, s->v1B8.begin, s->v1B8.end);
    S4R_EcoVectorFree(&s->v1B8);

    S4R_EcoSector_DtorElems1A8(&s->v1A8, s->v1A8.begin, s->v1A8.end);
    S4R_EcoVectorFree(&s->v1A8);

    S4R_EcoSector_Release198(&s->v198);
    S4R_EcoSector_Release188(&s->v188);
    S4R_NO_TAIL_JUMP(); /* keeps the last call in this function: the original's ret 0 is not a tail jump */
}
