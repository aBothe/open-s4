/*
 * EcoSectorPlanner_KindRecords.cpp - EcoSectorPlanner::BuildKindRecords (0x198130D0, virtual slot 0 of vtable 0x19816298;
 * thiscall, two arguments: kind, request; ret 8; returns the result list in eax) of EconomyAI.dll.
 *
 * The constructors and list calls of the node classes are members (nodes/, planning/EcoCandidateEntry). The node search
 * 0x1980A560 is EcoNumberedNodeRegistry::LinkedNodeOfId.
 *
 * The body is the original's control flow: the labels are the block addresses of the listing, so each branch can be checked
 * against it. The stack slots are named by their use: [esp+0x10] is `list`, [esp+0x28] is `scratch` (the request, then the
 * key, then each new block), [esp+0x24] (the temporary blocks of the kind 3 and kind 5 branches) is `fresh`. The exception
 * frame and its state numbers are not reproduced. Names of the record and table fields are guesses (see the headers).
 *
 * Table: the kind rows are the entries of EcoRecordTable (0x19819CB8 in the DLL; 0x20 bytes each, indexed by
 * EcoSectorPlanner::rowIndex). The bodies read them by byte offset (+0x0C, +0x10, and +0x0C/+0x10 plus 4 * key).
 *
 * Conflicts (see EcoSectorPlanner.hpp): +0x2C (valueOne) and +0x3C (valueTwo) are object pointers here, the header types them
 * as int32_t; EcoDecisionPlanner (same vtable) names +0x3C a byte. Both are kept as the original reads them.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/nodes/EcoListOwner.hpp"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"

namespace engine {
namespace economyai {

namespace {

/* the values the original stores in +0x24 (status) before an allocation of its branch: 1, 2 or 3 (meaning not known) */
constexpr int32_t kStatusOne = 1;
constexpr int32_t kStatusTwo = 2;
constexpr int32_t kStatusThree = 3;

/* the value that the tails pass as the first argument of the 0x198027A0 calls (0x14 in the listing) */
constexpr int32_t kTailFirstArgument = 0x14;

/* a value of a register or stack slot as a pointer, and back */
void *WordAsPointer(int32_t word)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

int32_t PointerAsWord(const void *pointer)
{
    return static_cast<int32_t>(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pointer)));
}

/* the EcoListOwner that is returned to the caller of the kind (0x19802690) */
void *ConstructHolder(void *block)
{
    return ::new (block) EcoListOwner();
}

/* the entry of an owner node (0x19802110) */
void *ConstructRecord(void *block)
{
    return ::new (block) EcoCandidateEntry();
}

/* an EcoKeyNode with zero key words (0x19802A10) */
void *ConstructTask(void *block)
{
    return ::new (block) EcoKeyNode();
}

/* 0x19801F50 (ret 8: the entry and a value): stores value14 of the entry, the number of alternatives to score */
void SetScoredLimit(void *entry, int32_t limit)
{
    static_cast<EcoCandidateEntry *>(entry)->value14 = limit;
}

/* 0x19802970: an EcoKeyNode with the four key words; the block as a word */
int32_t ConstructKeyNode(void *block, int32_t first, int32_t second, int32_t third, int32_t fourth)
{
    return PointerAsWord(::new (block) EcoKeyNode(first, second, third, fourth));
}

EcoListNode *NodeOfWord(int32_t word)
{
    return static_cast<EcoListNode *>(WordAsPointer(word));
}

/* 0x198027A0 */
void AppendOwnerNode(void *owner, int32_t value, int32_t ownedNode)
{
    static_cast<EcoListOwner *>(owner)->AddOwnerNode(value, NodeOfWord(ownedNode));
}

/* 0x198027E0 */
void InsertOwnerNode(void *owner, int32_t value, int32_t ownedNode, int32_t entry)
{
    static_cast<EcoListOwner *>(owner)->InsertOwnerNodeSorted(value, NodeOfWord(ownedNode),
                                                              static_cast<EcoCandidateEntry *>(WordAsPointer(entry)));
}

/* the dword at a byte offset of the kind row `rowIndex` (an entry of EcoRecordTable) */
int32_t KindRowWord(int32_t rowIndex, uintptr_t byteOffset)
{
    return EcoRecordTable::Word(rowIndex, static_cast<uint32_t>(byteOffset));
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
        temp = ConstructKeyNode(fresh, rowKey, idOrNone, 0, 0);
    else
        temp = 0;
    AppendOwnerNode(object, 1, temp);
    if (KindRowWord(rowIndex, 0x10) == 0)
        goto Exit;
    fresh = EconomyNew(0x18);
    object = (fresh != nullptr) ? ConstructRecord(fresh) : nullptr;
    SetScoredLimit(object, 5);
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
    temp = ConstructKeyNode(scratch, 0, 0, 0, 0);
    AppendOwnerNode(list, kTailFirstArgument, temp);
    goto Exit;

Block_1981366E:
    AppendOwnerNode(list, kTailFirstArgument, 0);
    goto Exit;

    /* the found branch of kind 3 and the found branch of kind 5 (0x19813421): appended with 4 (0x198027E0) */
Block_19813421:
    if (scratch != nullptr)
        temp = ConstructKeyNode(scratch, keyPlusOne, 0, 0, idOrNone);
    else
        temp = 0;
    InsertOwnerNode(list, 4, temp, PointerAsWord(object));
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
        temp = ConstructKeyNode(scratch, rowValue, idOrNone, 0, 0);
    else
        temp = 0;
    AppendOwnerNode(list, 1, temp);
    if (KindRowColumnWord(rowIndex, 0x10, key) == 0)
        goto Exit;
    scratch = EconomyNew(0x18);
    object = (scratch != nullptr) ? ConstructRecord(scratch) : nullptr;
    SetScoredLimit(object, 5);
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
        temp = ConstructKeyNode(scratch, 0, 0, 0, 0);
    else
        temp = 0;
    AppendOwnerNode(list, kTailFirstArgument, temp);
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
        temp = ConstructKeyNode(scratch, key, valueAt10, 0, valueAt18);
    else
        temp = 0;
    AppendOwnerNode(list, 1, temp);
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
    AppendOwnerNode(list, kTailFirstArgument, temp);
    goto Exit;

Block_19813599:
    scratch = EconomyNew(0x18);
    if (scratch != nullptr)
        scratch = ConstructRecord(scratch);
    else
        scratch = nullptr;
    SetScoredLimit(scratch, 5);
    indexedNode = static_cast<EcoNumberedNodeRegistry *>(WordAsPointer(valueTwo))->LinkedNodeOfId(valueAt10);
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
        temp = ConstructKeyNode(scratch, indexedNode->id, valueAt10, 0, valueAt18);
    else
        temp = 0;
    AppendOwnerNode(list, 8, temp);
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
    temp = ConstructKeyNode(scratch, key, valueAt10, 0, 0);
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
    temp = ConstructKeyNode(scratch, key, 0, valueAt10, valueAt18);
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
    AppendOwnerNode(object, 1, temp);
    goto Exit;

    /* the shared tail of kinds 3, 6, 7 and 9 (0x198137B9): appended to object with 0x14 */
Block_198137B9:
    if (scratch != nullptr)
        temp = ConstructKeyNode(scratch, 0, 0, 0, 0);
    else
        temp = 0;
    AppendOwnerNode(object, kTailFirstArgument, temp);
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
    AppendOwnerNode(object, kTailFirstArgument, temp);
    goto Exit;

Block_1981382B:
    valueAt18 = request->thirdValue;
    scratch = EconomyNew(0x1C);
    if (scratch != nullptr)
        temp = ConstructKeyNode(scratch, 0x2E, 0, valueAt10, valueAt18);
    else
        temp = 0;
    AppendOwnerNode(object, 1, temp);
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
