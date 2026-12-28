/*
 * EcoSectorPlanner_KindRecords.cpp - EcoSectorPlanner::BuildKindRecords (0x198130D0, virtual slot 0 of vtable 0x19816298;
 * thiscall, two arguments: kind, request; ret 8; returns the result list in eax) of EconomyAI.dll.
 *
 * Rewrite boundary: the functions that are still original are called by their address (aliases below): EconomyNew
 * (0x19814828), the constructors 0x19802690, 0x19802110, 0x19802A10, the base functions 0x19801F50, 0x198027A0, 0x198027E0,
 * 0x19802970 and the node search 0x1980A560. The rebuilt members (EcoNodeRegistry, EcoSectorStorage, EcoStockRecord) are called
 * as members.
 *
 * The body is the original's control flow: the labels are the block addresses of the listing, so each branch can be checked
 * against it. The stack slots are named by their use: [esp+0x10] is `list`, [esp+0x28] is `scratch` (the request, then the
 * key, then each new block), [esp+0x24] (the temporary blocks of the kind 3 and kind 5 branches) is `fresh`. The exception
 * frame and its state numbers are not reproduced. Names of the record and table fields are guesses (see the headers).
 *
 * Table: the kind rows at 0x19819CB8 (0x20 bytes each, indexed by EcoSectorPlanner::rowIndex). The table has no C++ type, so
 * the bodies use byte offsets into the row (+0x0C, +0x10, and +0x0C/+0x10 plus 4 * key).
 *
 * Conflicts (see EcoSectorPlanner.hpp): +0x2C (valueOne) and +0x3C (valueTwo) are object pointers here, the header types them
 * as int32_t; EcoDecisionPlanner (same vtable) names +0x3C a byte. Both are kept as the original reads them.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoStockRecord.hpp"

namespace engine {
namespace economyai {

namespace {

/* the kind table (global at 0x19819CB8, 0x20-byte rows) */
constexpr uintptr_t kKindRowTableAddress = 0x19819CB8u;
constexpr uintptr_t kKindRowBytes = 0x20u;

/* the values the original stores in +0x24 (status) before an allocation of its branch: 1, 2 or 3 (meaning not known) */
constexpr int32_t kStatusOne = 1;
constexpr int32_t kStatusTwo = 2;
constexpr int32_t kStatusThree = 3;

/* the value that the tails pass as the first argument of the 0x198027A0 calls (0x14 in the listing) */
constexpr int32_t kTailFirstArgument = 0x14;

/* 0x19801F50 (thiscall, two arguments: first, second; ret 8): a base function of the planner, called with (object, 5) */
using PlannerBaseCallFn = void(CC_THISCALL *)(void *self, int32_t first, int32_t second);

/* 0x19802690, 0x19802110, 0x19802A10 (thiscall, no arguments; ret 0; each returns its this): the constructors of the holder
 * (0x19802690), the 0x18-byte record (0x19802110) and the 0x1C-byte task (0x19802A10) */
using ConstructReturningThisFn = void *(CC_THISCALL *)(void *self);

/* 0x19802970 (thiscall, four arguments: first, second, third, fourth; ret 0x10; returns eax) */
using PlannerRecordFn = int32_t(CC_THISCALL *)(void *self, int32_t first, int32_t second, int32_t third, int32_t fourth);

/* 0x198027A0 (thiscall, two arguments: first, second; ret 8): appends a result to the list or object */
using PlannerAppendFn = void(CC_THISCALL *)(void *self, int32_t first, int32_t second);

/* 0x198027E0 (thiscall, three arguments: first, second, third; ret 0xC) */
using PlannerAppendThreeFn = void(CC_THISCALL *)(void *self, int32_t first, int32_t second, int32_t third);

/* 0x1980A560 (thiscall, one argument: value; ret 4; returns a node): the node whose id is read at +0x0C */
using PlannerIndexedNodeFn = void *(CC_THISCALL *)(void *self, int32_t value);

/* a value of a register or stack slot as a pointer, and back */
void *WordAsPointer(int32_t word)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

int32_t PointerAsWord(const void *pointer)
{
    return static_cast<int32_t>(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pointer)));
}

/* the dword at a byte offset of the kind row `rowIndex` (the table has no C++ type) */
int32_t KindRowWord(int32_t rowIndex, uintptr_t byteOffset)
{
    const uintptr_t row = kKindRowTableAddress + static_cast<uintptr_t>(static_cast<uint32_t>(rowIndex)) * kKindRowBytes;
    return *reinterpret_cast<const int32_t *>(row + byteOffset);
}

/* the dword at firstByte + 4 * column of the kind row (the row is indexed by the key) */
int32_t KindRowColumnWord(int32_t rowIndex, uintptr_t firstByte, int32_t column)
{
    return KindRowWord(rowIndex, firstByte + static_cast<uintptr_t>(static_cast<uint32_t>(column)) * 4u);
}

/* the registry object of the planner (ecx of 0x1980F6E0 and 0x1980FCD0 is [esi+0x2c]) */
EcoNodeRegistry *NodeRegistryOf(const EcoSectorPlanner *planner)
{
    return reinterpret_cast<EcoNodeRegistry *>(WordAsPointer(planner->valueOne));
}

/* the storage object of the planner (ecx of 0x1980B840 is [esi+0x2c]) */
EcoSectorStorage *SectorStorageOf(const EcoSectorPlanner *planner)
{
    return reinterpret_cast<EcoSectorStorage *>(WordAsPointer(planner->valueOne));
}

/* 0x19814828 is EconomyNew (EconomyMemory.hpp) */
void *ConstructHolder(void *block)
{
    return reinterpret_cast<ConstructReturningThisFn>(0x19802690u)(block);
}

void *ConstructRecord(void *block)
{
    return reinterpret_cast<ConstructReturningThisFn>(0x19802110u)(block);
}

void *ConstructTask(void *block)
{
    return reinterpret_cast<ConstructReturningThisFn>(0x19802A10u)(block);
}

void CallPlannerBase19801F50(void *planner, int32_t first, int32_t second)
{
    reinterpret_cast<PlannerBaseCallFn>(0x19801F50u)(planner, first, second);
}

int32_t CallRecord19802970(void *object, int32_t first, int32_t second, int32_t third, int32_t fourth)
{
    return reinterpret_cast<PlannerRecordFn>(0x19802970u)(object, first, second, third, fourth);
}

void CallAppend198027A0(void *object, int32_t first, int32_t second)
{
    reinterpret_cast<PlannerAppendFn>(0x198027A0u)(object, first, second);
}

void CallAppend198027E0(void *object, int32_t first, int32_t second, int32_t third)
{
    reinterpret_cast<PlannerAppendThreeFn>(0x198027E0u)(object, first, second, third);
}

void *CallIndexedNode1980A560(void *object, int32_t value)
{
    return reinterpret_cast<PlannerIndexedNodeFn>(0x1980A560u)(object, value);
}

} /* namespace */

/* 0x198130D0 (thiscall, two arguments: kind, request; ret 8; returns the list in eax). Block addresses are the labels. */
void *EcoSectorPlanner::BuildKindRecords(int32_t kind, EcoPlanRequest *requestArgument)
{
    EcoPlanRequest *request = requestArgument;
    void *list = nullptr;                  /* [esp+0x10]: the result, also the object of the later appends (ebp) */
    void *object = nullptr;                /* ebp: the list until it is reassigned by a constructor */
    int32_t idOrNone = -1;                 /* ebx: request->firstValue, or -1 at the start */
    void *scratch = requestArgument;       /* [esp+0x28]: the request argument, then keys and new blocks */
    void *fresh = nullptr;                 /* the block of the kind 3 and kind 5 branches */
    void *record = nullptr;                /* a new stock record (the argument of AddRecord) */
    int32_t key = 0;                       /* request->key */
    int32_t rowKey = 0;                    /* edi: the row's dword at +0x0C (kind 3) */
    int32_t keyPlusOne = 0;                /* key + 1 (edi after lea or inc) */
    int32_t temp = 0;                      /* eax: the result of a call that is passed on */
    int32_t found = 0;                     /* a node id or an EcoNodeRegistry search result */
    int32_t rowValue = 0;                  /* the kind row's dword at +0x0C + 4 * key (kind 5) */
    int32_t valueAt10 = 0;                 /* request->firstValue, once loaded */
    int32_t valueAt18 = 0;                 /* request->thirdValue, once loaded */
    EcoNode *node = nullptr;               /* the node of a key search (eax) */
    EcoNode *indexedNode = nullptr;        /* the node of 0x1980A560 (ebx in kind 4) */
    EcoNodeRegistry *registry = nullptr;
    uint32_t caseIndex = 0;

    /* 0x198130D0..0x19813126: the holder of the result list (a four-byte block with its constructor) */
    {
        void *holder = EconomyNew(4);
        object = nullptr;
        if (holder != nullptr)
            object = ConstructHolder(holder);
    }
    list = object;
    idOrNone = -1;

    /* kind - 3 as an unsigned value; kinds 3 to 10 are the cases, anything else returns the list (0x19813867) */
    caseIndex = static_cast<uint32_t>(kind) - 3u;
    if (caseIndex > 7u)
        goto Exit;
    switch (caseIndex) {
    case 0: goto Block_1981312F;
    case 1: goto Block_1981354B;
    case 2: goto Block_198132C9;
    case 3: goto Block_1981346F;
    case 4: goto Exit;
    case 5: goto Block_198136C1;
    case 6: goto Block_19813739;
    case 7: goto Block_198137EB;
    }
    goto Exit;

    /* ---- kind 3 (0x1981312F) ---- */
Block_1981312F:
    rowKey = KindRowWord(rowIndex, 0x0C);
    key = request->key;
    idOrNone = request->firstValue;
    if (idOrNone != 0)
        goto Block_19813178;
    if (request->secondValue != 0)
        goto Block_19813178;
    status = kStatusThree;
    scratch = EconomyNew(0x1C);
    goto Block_198137B9;

Block_19813178:
    fresh = EconomyNew(0x1C);
    if (fresh != nullptr)
        temp = CallRecord19802970(fresh, rowKey, idOrNone, 0, 0);
    else
        temp = 0;
    CallAppend198027A0(object, 1, temp);
    if (KindRowWord(rowIndex, 0x10) == 0)
        goto Exit;
    fresh = EconomyNew(0x18);
    object = (fresh != nullptr) ? ConstructRecord(fresh) : nullptr;
    CallPlannerBase19801F50(this, PointerAsWord(object), 5);
    keyPlusOne = key + 1;
    registry = NodeRegistryOf(this);
    found = registry->FindIdOfKindBNode(configuredValue, 4, keyPlusOne, 0, 0, idOrNone);
    if (found != 0)
        goto Block_198132AE;
    scratch = EconomyNew(0x6C);
    record = nullptr;
    if (scratch != nullptr)
        record = reinterpret_cast<EcoStockRecord *>(scratch)->Construct(this, configuredValue, 4, keyPlusOne, 0, 0, idOrNone, object);
    SectorStorageOf(this)->AddRecord(reinterpret_cast<EcoSectorRecord *>(record));
    status = kStatusTwo;
    scratch = EconomyNew(0x1C);
    goto Block_19813287;

Block_198132AE:
    scratch = EconomyNew(0x1C);
    goto Block_19813421;

    /* ---- shared tail: the block of the kind is given a value and appended with 0x14 (0x19813287, 0x1981366E) ---- */
Block_19813287:
    if (scratch == nullptr)
        goto Block_1981366E;
    temp = CallRecord19802970(scratch, 0, 0, 0, 0);
    CallAppend198027A0(list, kTailFirstArgument, temp);
    goto Exit;

Block_1981366E:
    CallAppend198027A0(list, kTailFirstArgument, 0);
    goto Exit;

    /* the found branch of kind 3 and the found branch of kind 5 (0x19813421): appended with 4 (0x198027E0) */
Block_19813421:
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, keyPlusOne, 0, 0, idOrNone);
    else
        temp = 0;
    CallAppend198027E0(list, 4, temp, PointerAsWord(object));
    goto Exit;

    /* ---- kind 5 (0x198132C9) ---- */
Block_198132C9:
    key = request->key;
    idOrNone = request->firstValue;
    rowValue = KindRowColumnWord(rowIndex, 0x0C, key);
    object = WordAsPointer(rowValue);
    registry = NodeRegistryOf(this);
    node = registry->FindKindCNodeByField2C(rowValue);
    if (node == nullptr)
        goto Block_19813450;
    if (node->field30 != 0)
        goto Block_19813450;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, rowValue, idOrNone, 0, 0);
    else
        temp = 0;
    CallAppend198027A0(list, 1, temp);
    if (KindRowColumnWord(rowIndex, 0x10, key) == 0)
        goto Exit;
    scratch = EconomyNew(0x18);
    object = (scratch != nullptr) ? ConstructRecord(scratch) : nullptr;
    CallPlannerBase19801F50(this, PointerAsWord(object), 5);
    keyPlusOne = key + 1;
    registry = NodeRegistryOf(this);       /* 0x19813390 re-reads [esi+0x2c] after the base call */
    found = registry->FindIdOfKindBNode(configuredValue, 4, keyPlusOne, 0, 0, idOrNone);
    if (found != 0)
        goto Block_1981340B;
    scratch = EconomyNew(0x6C);
    record = nullptr;
    if (scratch != nullptr)
        record = reinterpret_cast<EcoStockRecord *>(scratch)->Construct(this, configuredValue, 4, keyPlusOne, 0, 0, idOrNone, object);
    SectorStorageOf(this)->AddRecord(reinterpret_cast<EcoSectorRecord *>(record));
    status = kStatusTwo;
    scratch = EconomyNew(0x1C);
    goto Block_19813287;

Block_1981340B:
    scratch = EconomyNew(0x1C);
    goto Block_19813421;

Block_19813450:
    status = kStatusOne;
    scratch = EconomyNew(0x1C);
    goto Block_198134BD;

    /* the shared tail of the kind 5 and kind 6 failures (0x198134BD): appended with 0x14 */
Block_198134BD:
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, 0, 0, 0, 0);
    else
        temp = 0;
    CallAppend198027A0(list, kTailFirstArgument, temp);
    goto Exit;

    /* ---- kind 6 (0x1981346F) ---- */
Block_1981346F:
    key = request->key;
    registry = NodeRegistryOf(this);
    node = registry->FindKindCNodeByField2C(key);
    if (node == nullptr)
        goto Block_19813529;
    if (node->field30 != 0)
        goto Block_19813529;
    valueAt10 = request->firstValue;
    if (valueAt10 != 0)
        goto Block_198134E8;
    valueAt18 = request->thirdValue;
    if (valueAt18 != 0)
        goto Block_198134E8;
    status = kStatusThree;
    scratch = EconomyNew(0x1C);
    goto Block_198134BD;

Block_198134E8:
    valueAt18 = request->thirdValue;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, key, valueAt10, 0, valueAt18);
    else
        temp = 0;
    CallAppend198027A0(list, 1, temp);
    goto Exit;

Block_19813529:
    status = kStatusOne;
    scratch = EconomyNew(0x1C);
    goto Block_198137B9;

    /* ---- kind 4 (0x1981354B) ---- */
Block_1981354B:
    valueAt10 = request->firstValue;
    valueAt18 = request->thirdValue;
    if (valueAt10 != 0)
        goto Block_19813599;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = PointerAsWord(ConstructTask(scratch));
    else
        temp = 0;
    status = kStatusThree;
    CallAppend198027A0(list, kTailFirstArgument, temp);
    goto Exit;

Block_19813599:
    scratch = EconomyNew(0x18);
    if (scratch != nullptr)
        scratch = ConstructRecord(scratch);
    else
        scratch = nullptr;
    CallPlannerBase19801F50(this, PointerAsWord(scratch), 5);
    indexedNode = static_cast<EcoNode *>(CallIndexedNode1980A560(WordAsPointer(valueTwo), valueAt10));
    registry = NodeRegistryOf(this);
    found = registry->FindIdOfKindBNode(configuredValue, 8, indexedNode->id, valueAt10, 0, valueAt18);
    if (found != 0)
        goto Block_19813680;
    fresh = EconomyNew(0x6C);
    record = nullptr;
    if (fresh != nullptr)
        record = reinterpret_cast<EcoStockRecord *>(fresh)->Construct(this, configuredValue, 8, indexedNode->id, valueAt10, 0, valueAt18, scratch);
    SectorStorageOf(this)->AddRecord(reinterpret_cast<EcoSectorRecord *>(record));
    status = kStatusTwo;
    scratch = EconomyNew(0x1C);
    goto Block_19813287;

Block_19813680:
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, indexedNode->id, valueAt10, 0, valueAt18);
    else
        temp = 0;
    CallAppend198027A0(list, 8, temp);
    goto Exit;

    /* ---- kind 8 (0x198136C1) ---- */
Block_198136C1:
    key = request->key;
    registry = NodeRegistryOf(this);
    node = registry->FindKindCNodeByField2C(key);
    if (node == nullptr)
        goto Block_19813717;
    if (node->field30 != 0)
        goto Block_19813717;
    valueAt10 = request->firstValue;
    scratch = EconomyNew(0x1C);
    if (scratch == nullptr)
        goto Block_1981378D;
    temp = CallRecord19802970(scratch, key, valueAt10, 0, 0);
    goto Block_1981385D;

Block_19813717:
    status = kStatusOne;
    scratch = EconomyNew(0x1C);
    goto Block_198137B9;

    /* ---- kind 9 (0x19813739) ---- */
Block_19813739:
    key = request->key;
    registry = NodeRegistryOf(this);
    node = registry->FindKindCNodeByField2C(key);
    if (node == nullptr)
        goto Block_1981379C;
    if (node->field30 != 0)
        goto Block_1981379C;
    valueAt10 = request->firstValue;
    valueAt18 = request->thirdValue;
    scratch = EconomyNew(0x1C);
    if (scratch == nullptr)
        goto Block_1981378D;
    temp = CallRecord19802970(scratch, key, 0, valueAt10, valueAt18);
    goto Block_1981385D;

Block_1981379C:
    status = kStatusOne;
    scratch = EconomyNew(0x1C);
    goto Block_198137B9;

    /* the null block of kinds 8 and 9: no value (0x1981378D) */
Block_1981378D:
    temp = 0;

    /* the value of kinds 8 and 9 is appended to object (0x1981385D, 0x19813860) */
Block_1981385D:
    CallAppend198027A0(object, 1, temp);
    goto Exit;

    /* the shared tail of kinds 3, 6, 7 and 9 (0x198137B9): appended to object with 0x14 */
Block_198137B9:
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, 0, 0, 0, 0);
    else
        temp = 0;
    CallAppend198027A0(object, kTailFirstArgument, temp);
    goto Exit;

    /* ---- kind 10 (0x198137EB) ---- */
Block_198137EB:
    valueAt10 = request->firstValue;
    if (valueAt10 != 0)
        goto Block_1981382B;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = PointerAsWord(ConstructTask(scratch));
    else
        temp = 0;
    status = kStatusThree;
    CallAppend198027A0(object, kTailFirstArgument, temp);
    goto Exit;

Block_1981382B:
    valueAt18 = request->thirdValue;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = CallRecord19802970(scratch, 0x2E, 0, valueAt10, valueAt18);
    else
        temp = 0;
    CallAppend198027A0(object, 1, temp);
    goto Exit;

Exit:
    return list;
}

/* Hook entry point: the original calling convention (thiscall, two arguments, ret 8), the member does the work. */
void *CC_THISCALL S4R_EcoSectorPlanner_BuildKindRecords(EcoSectorPlanner *self, int32_t kind, EcoPlanRequest *request)
{
    void *result = self->BuildKindRecords(kind, request);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
