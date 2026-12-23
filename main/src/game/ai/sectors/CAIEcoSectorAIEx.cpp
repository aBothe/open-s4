/**
 * @file CAIEcoSectorAIEx.cpp
 * @brief CAIEcoSectorAIEx (namespace game::ai): the deleting destructor (0x507DA0) and Execute (0x507C60).
 * @details
 *   The vtable is 0x5F6108 (no base class).
 */

/*
 * CAIEcoSectorAIEx.cpp - the AI of one eco sector (CAIEcoSectorAIEx.hpp). Rebuilt: slot 0 (the deleting destructor)
 * and slot 1 (Execute). Helpers, kept as calls to the original code:
 *   0x509790  the check of a sector against a player (cdecl; bool): the sector's table entry at 0x7798A4 has +0xC equal
 *             to the player; a sector id of 0x4000 or more, or an empty entry, gives false
 * The sync trace ring is read through util::CTraceRing (CTraceRing.cpp), the AI random counter through AIRandom().
 */
#include "s4.h"
#include "game/ai/sectors/CAIEcoSectorAIEx.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "util/CTraceRing.hpp"

using game::ai::sectors::CAIEcoSectorAIEx;

namespace {

/* the check of a sector against a player (0x509790): cdecl, two stack arguments */

/* the pool of the objects at 0x7D2938: the head of the free list (a signed index); each node is 48 bytes from the base */
#define AI_ECO_POOL_BASE    0x007D2938u
#define AI_ECO_POOL_NODE    48u
#define AI_ECO_POOL_OBJECT  48

/* the trace lines of Execute (the original's texts, in the sync ring) */
const char *const kBeforeExecuteFormat = reinterpret_cast<const char *>(0x0065EABC);
const char *const kAfterExecuteFormat = reinterpret_cast<const char *>(0x0065EA88);

/* the trace line before the run: the format, the sector and the random counter (the entry is skipped when tracing is off) */
void TraceBefore(const CAIEcoSectorAIEx *self, uint32_t counter)
{
    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr) {
        entry->format = kBeforeExecuteFormat;
        entry->a = static_cast<unsigned>(self->sector);
        entry->b = counter;
    }
}

/* the trace line after the run: the format and the random counter */
void TraceAfter(uint32_t counter)
{
    util::STraceEntry *entry = util::CTraceRing::Instance().Next();
    if (entry != nullptr) {
        entry->format = kAfterExecuteFormat;
        entry->a = counter;
    }
}

/* the pool node of index n: 0x7D2938 + n * 48 (its +4 and +8 are the links of the free list) */
int32_t *PoolNode(int32_t n)
{
    return reinterpret_cast<int32_t *>(AI_ECO_POOL_BASE + static_cast<uint32_t>(n) * AI_ECO_POOL_NODE);
}

} /* namespace */

namespace game::ai::sectors {

/* 0x507DA0 (ret 4): slot 0, the deleting destructor. The object's body runs, then its slot is put back on the free list:
   the index n is (object - base - 4) / 48 (signed; the original divides by the node size through 0x2AAAAAAB, sar 3); the node gets prev -1 and next = the old head; the old head's +4 is n;
   the head is n. A null object does nothing. */
void CAIEcoSectorAIEx::DeletingDtor(CAIEcoSectorAIEx *self)
{
    if (self == nullptr)
        return;
    self->DtorBody();

    const int32_t n = static_cast<int32_t>(reinterpret_cast<uintptr_t>(self) - AI_ECO_POOL_BASE - 4u) / AI_ECO_POOL_OBJECT;
    int32_t *node = PoolNode(n);
    node[1] = -1;
    const int32_t head = GAME_VAR(int32_t, AI_ECO_POOL_BASE);
    node[2] = head;
    if (head >= 0)
        PoolNode(head)[1] = n;
    GAME_VAR(int32_t, AI_ECO_POOL_BASE) = n;
}

/* 0x507C60 (ret 4): slot 1, Execute. Does nothing without the object at +0x2C or when the sector does not belong to the
   player. Otherwise it writes the trace line with the sector and the random counter, runs the object at +0x2C (its
   vtable slot 1, stdcall with the object on the stack), and writes the trace line with the counter again. */
void CAIEcoSectorAIEx::Execute()
{
    if (this->ownedB == nullptr)
        return;
    if (!S4R_CEcoSectorManager_SerialMatches(static_cast<uint32_t>(this->sector), static_cast<uint32_t>(this->player)))
        return;

    TraceBefore(this, AIRandom().counter);

    void *object = this->ownedB;
    void **vtable = *reinterpret_cast<void ***>(object);
    reinterpret_cast<void (CC_STDCALL *)(void *)>(vtable[1])(object);

    TraceAfter(AIRandom().counter);
}

/* 0x507BA0 (thiscall, no arguments; ret 0): the destructor body (see the header). The item vector's copy loop of the original runs
   from the begin to the end, and both are the same value at its start, so it never copies: only the end is set to the begin. */
void CAIEcoSectorAIEx::DtorBody()
{
    vptr = 0x005F6108;
    if (ownedB != nullptr) {
        void *object = ownedB;
        void **vtable = *reinterpret_cast<void ***>(object);
        reinterpret_cast<void (CC_STDCALL *)(void *)>(vtable[0])(object);
        ownedB = nullptr;
    }
    if (ownedA != nullptr) {
        void *object = ownedA;
        void **vtable = *reinterpret_cast<void ***>(object);
        reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(vtable[1])(object, 1);
        ownedA = nullptr;
    }
    listEnd = listBegin;
    unk14 = 0;
    game_delete(listBegin);
    listBegin = nullptr;
    listEnd = nullptr;
    listCap = nullptr;
}

} /* namespace game::ai::sectors */

/* 0x507BA0: thunk to CAIEcoSectorAIEx::DtorBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAIEcoSectorAIEx_DtorBody(CAIEcoSectorAIEx *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x507DA0: thunk to CAIEcoSectorAIEx::DeletingDtor */
void CC_STDCALL S4R_CAIEcoSectorAIEx_DeletingDtor(CAIEcoSectorAIEx *self)
{
    CAIEcoSectorAIEx::DeletingDtor(self);
}

/* 0x507C60: thunk to CAIEcoSectorAIEx::Execute */
void CC_STDCALL S4R_CAIEcoSectorAIEx_Execute(CAIEcoSectorAIEx *self)
{
    self->Execute();
}
