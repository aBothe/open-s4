/**
 * @file CAIEcoSectorAIEx.cpp
 * @brief CAIEcoSectorAIEx (namespace game::ai): the deleting destructor (0x507DA0) and Execute (0x507C60).
 * @details
 *   The vtable is 0x5F6108 (no base class).
 */

/*
 * CAIEcoSectorAIEx.cpp - the AI of one eco sector (CAIEcoSectorAIEx.hpp). Rebuilt: slot 0 (the deleting destructor)
 * and slot 1 (Execute). Helpers, kept as calls to the original code:
 *   0x509790  the check of a sector against its serial (cdecl; bool): the sector's table entry at 0x7798A4 has +0xC equal
 *             to the serial; a sector id of 0x4000 or more, or an empty entry, gives false
 * The sync trace ring is read through util::CTraceRing (CTraceRing.cpp), the AI random counter through AIRandom().
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "game/ai/sectors/CAIEcoSectorAIEx.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/ecosector/CEcoManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "util/CTraceRing.hpp"
#include "engine/economyai/sector/IAIEcoSectorAI.hpp"

using game::ai::sectors::CAIEcoSectorAIEx;

namespace {

/* the check of a sector against its serial (0x509790): cdecl, two stack arguments */

/* the pool of the objects at 0x7D2938: the head of the free list (a signed index); each node is 48 bytes from the base */
#define AI_ECO_POOL_NODE    48u
#define AI_ECO_POOL_OBJECT  48

/* the trace lines of Execute (the original's texts, in the sync ring) */
const char *const kBeforeExecuteFormat = "Before IAIEcoSectorAI->Execute(): eco-sector %u, rand counter %u";
const char *const kAfterExecuteFormat = "After IAIEcoSectorAI->Execute(): rand counter %u";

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

/* a slot of the pool: a used slot holds the object from +0x04 on, a free one the links of the free list there */
struct EcoPoolNode {
    uint32_t dword00;    /* +0x00: slot 0's is the head of the free list */
    int32_t  previous;   /* +0x04 */
    int32_t  next;       /* +0x08 */
    uint8_t  rest[AI_ECO_POOL_NODE - 0x0C];
};
static_assert(sizeof(EcoPoolNode) == AI_ECO_POOL_NODE, "EcoPoolNode size");

/* the pool node of index n: 0x7D2938 + n * 48 */
EcoPoolNode *PoolNode(int32_t n)
{
    return reinterpret_cast<EcoPoolNode *>(game::ai::sectors::CAIEcoSectorAIEx::Pool()) + static_cast<uint32_t>(n);
}

} /* namespace */

namespace game::ai::sectors {

/* 0x507DA0 (slot 0, ret 4): the deleting destructor. The object's body runs, then its slot is put back on the free list:
   the index n is (object - base - 4) / 48 (signed; the original divides by the node size through 0x2AAAAAAB, sar 3); the node gets prev -1 and next = the old head; the old head's +4 is n;
   the head is n. The callers always pass a live child (the child arrays hold no null entry in these loops). */
void CAIEcoSectorAIEx::DeletingDtor()
{
    DtorBody();

    const int32_t n = static_cast<int32_t>(reinterpret_cast<uintptr_t>(this) - reinterpret_cast<uintptr_t>(Pool()) - 4u) / AI_ECO_POOL_OBJECT;
    EcoPoolNode *node = PoolNode(n);
    node->previous = -1;
    const int32_t head = CAIEcoSectorAIEx::PoolHead();
    node->next = head;
    if (head >= 0)
        PoolNode(head)->previous = n;
    CAIEcoSectorAIEx::PoolHead() = n;
}

/* 0x507C60 (ret 4): slot 1, Execute. Does nothing without the object at +0x2C or when the sector does not belong to the
   player. Otherwise it writes the trace line with the sector and the random counter, runs the object at +0x2C (its
   vtable slot 1, stdcall with the object on the stack), and writes the trace line with the counter again. */
void CAIEcoSectorAIEx::Execute()
{
    if (this->ownedB == nullptr)
        return;
    if (!S4R_CEcoSectorManager_SerialMatches(static_cast<uint32_t>(this->sector), static_cast<uint32_t>(this->serial)))
        return;

    TraceBefore(this, AIRandom().counter);

    ownedB->StorageFinish();

    TraceAfter(AIRandom().counter);
}

/* 0x507AC0 (thiscall, two stack arguments: the parent sector, the sector id; ret 8; eax = this): the setup (see the header).
   The original's exception frame only cleans up a failed construction, and it is not reproduced. The order of the stores and calls
   is the original's: the item vector is built first (0x509C10 is CAIEventQueue::Construct on this + 0x10). The original stored the
   vptr of IAIUnknown while the item vector was built; the C++ object has no such step. */
CAIEcoSectorAIEx *CAIEcoSectorAIEx::Construct(CAINormalSectorAI *parent, uint32_t sectorId)
{
    queue.Construct();
    sector = static_cast<int32_t>(sectorId);
    serial = static_cast<int32_t>(game::ecosector::CEcoSectorManager::SectorSerial(sectorId));

    game::ecosector::CEcoSector *const table = game::ecosector::CEcoSectorManager::SectorSlot(sectorId);
    if (table != nullptr)
        table->SetByte384(0);

    tick = game::ai::CAIMain::GameTick();
    /* 0x4F7410: CEcoManager::Create (three stack arguments: the sector id, the parent, the item queue; the callee does not read ecx) */
    ownedA = game::ecosector::CEcoManager::Create(sectorId, static_cast<void *>(parent), &queue);
    /* the export of EconomyAI.dll (the original's import slot 0x5C1084) */
    ownedB = engine::economyai::IAIEcoSectorAI::CreateEcoSectorAI(static_cast<game::ecosector::IAIEcoManager *>(ownedA));

    /* slot 4 with the dword at 0x7D8940 */
    ownedB->SetValue(static_cast<int32_t>(game::ai::CAIMain::SaveValue()));
    return this;
}

/* 0x507D00 (cdecl, two arguments: the parent sector, the sector id; ret 0): the free list of the pool at 0x7D2938. The head is a signed
   index; when it is negative the result is null. Otherwise the head's node gives its next index (+8) as the new head, and the next
   node's +4 gets -1 (when the next index is not negative). The object at the node's +4 is constructed with Construct. The original's
   exception frame is not reproduced (it only undoes a failed construction). */
CAIEcoSectorAIEx *CAIEcoSectorAIEx::Create(CAINormalSectorAI *parent, uint32_t sectorId)
{
    const int32_t head = PoolHead();
    if (head < 0)
        return nullptr;
    EcoPoolNode *node = PoolNode(head);
    const int32_t next = node->next;
    PoolHead() = next;
    if (next >= 0)
        PoolNode(next)->previous = -1;
    /* the object lives at the node's +4 and is constructed there (its vptr and queue), then set up by Construct */
    CAIEcoSectorAIEx *object = new (static_cast<void *>(&node->previous)) CAIEcoSectorAIEx();
    return object->Construct(parent, sectorId);
}

/* 0x507A60 (cdecl, no arguments; ret 0): InitPool (see the header). The loop writes the nodes 1 to 510 in index order, as the original does. */
void CAIEcoSectorAIEx::InitPool()
{
    PoolHead() = 0;
    EcoPoolNode *first = PoolNode(0);
    first->previous = -1;
    first->next = 1;
    for (int32_t n = 1; n <= 510; ++n) {
        EcoPoolNode *node = PoolNode(n);
        node->previous = n - 1;
        node->next = n + 1;
    }
    /* node 511, the last one: prev 510, next -1 (the loop above writes nodes 1 to 510 only) */
    PoolNode(511)->previous = 0x1FE;
    PoolNode(511)->next = -1;
}

/* 0x507BA0 (thiscall, no arguments; ret 0): the destructor body (see the header). The item vector's copy loop of the original runs
   from the begin to the end, and both are the same value at its start, so it never copies: only the end is set to the begin. */
void CAIEcoSectorAIEx::DtorBody()
{
    if (ownedB != nullptr) {
        delete ownedB;
        ownedB = nullptr;
    }
    if (ownedA != nullptr) {
        delete static_cast<game::ecosector::IAIEcoManager *>(ownedA);
        ownedA = nullptr;
    }
    queue.items.last = queue.items.first;
    queue.head = 0;
    game_delete(queue.items.first);
    queue.items.first = nullptr;
    queue.items.last = nullptr;
    queue.items.end = nullptr;
}

/* 0x507E10 (thiscall, no argument, ret 0): PairIsValid (moved here from the child record of CAINormalSectorAI, the same object). The
   cdecl test 0x509790 (SerialMatches) of the sector and the serial; the result is the byte it returns. */
bool CAIEcoSectorAIEx::PairIsValid() const
{
    return game::ecosector::CEcoSectorManager::SerialMatches(static_cast<uint32_t>(sector), static_cast<uint32_t>(serial));
}

} /* namespace game::ai::sectors */

/* 0x507BA0: thunk to CAIEcoSectorAIEx::DtorBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CAIEcoSectorAIEx_DtorBody(CAIEcoSectorAIEx *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x507DA0: thunk to CAIEcoSectorAIEx::DeletingDtor (slot 0, stdcall with the object; ret 4) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_DeletingDtor(CAIEcoSectorAIEx *self)
{
    self->DeletingDtor();
    S4R_NO_TAIL_JUMP();
}

/* 0x507C60: thunk to CAIEcoSectorAIEx::Execute (slot 1, stdcall with the object; ret 4) */
void CC_STDCALL S4R_CAIEcoSectorAIEx_Execute(CAIEcoSectorAIEx *self)
{
    self->Execute();
    S4R_NO_TAIL_JUMP();
}

/* 0x507AC0: thunk to CAIEcoSectorAIEx::Construct (thiscall, two stack arguments, ret 8; eax = this) */
CAIEcoSectorAIEx *CC_THISCALL S4R_CAIEcoSectorAIEx_Construct(CAIEcoSectorAIEx *self, game::ai::sectors::CAINormalSectorAI *parent, uint32_t sectorId)
{
    CAIEcoSectorAIEx *result = self->Construct(parent, sectorId);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x507D00: thunk to CAIEcoSectorAIEx::Create (cdecl, two arguments, ret 0; eax = the object or null) */
CAIEcoSectorAIEx *CC_CDECL S4R_CAIEcoSectorAIEx_Create(game::ai::sectors::CAINormalSectorAI *parent, uint32_t sectorId)
{
    CAIEcoSectorAIEx *result = CAIEcoSectorAIEx::Create(parent, sectorId);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x507E10: thunk to CAIEcoSectorAIEx::PairIsValid (thiscall, no argument, ret 0) */
bool CC_THISCALL S4R_CAIEcoSectorAIEx_PairIsValid(const CAIEcoSectorAIEx *self)
{
    return self->PairIsValid();
}

void CC_CDECL S4R_CAIEcoSectorAIEx_InitPool(void)
{
    CAIEcoSectorAIEx::InitPool();
}
