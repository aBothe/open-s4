#ifdef S4R_TESTS

#ifndef S4R_AI_AIDIFFSHARED_HPP
#define S4R_AI_AIDIFFSHARED_HPP

#include "msvc6.h"
#include "ai/VisitPlan.hpp"
#include "ai/VisitState.hpp"

/* helpers shared by the AI differential self-tests: one definition each, in AIDiffShared.cpp */
namespace game::ai {

uint32_t NextRandom();
uint8_t *VisitCell(int x, int y);
void DrawVisitPlan(VisitPlan &p, int t);
const uint8_t *VisitVectorFirst(const uint8_t *self, uint32_t off);
uint32_t VisitVectorCount(const uint8_t *self, uint32_t off, uint32_t elem);
void SetVisitVector(uint8_t *self, uint32_t off, const void *data, uint32_t count, uint32_t elem);
void BuildVisitState(uint8_t *self, const VisitPlan &p);
void CollectVisitState(const uint8_t *self, VisitState &o);
void FreeVisitVectors(const uint8_t *self);
void CountVisitEffects(const VisitPlan &p, const VisitState &o, int effects[9], bool &outside);
bool CC_THISCALL FakeTilingSlot8(void *, int32_t x, int32_t y, int32_t nx, int32_t ny);
uint32_t PackVisit(int32_t x, int32_t y);
void SetTilingObject(void *obj);

/* the fake CTiling answers and its vtable, shared by the visit and slot tests */
extern uint32_t g_tilingMask;
extern uint32_t g_tilingCalls;
extern uint32_t g_tilingTrue;
extern uint32_t g_tilingSum;
extern void *g_fakeVtbl[9];
extern void *g_fakeObject[1];

} /* namespace game::ai */

#endif
#endif
