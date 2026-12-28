/*
 * EcoNodeRegistry.cpp - the functions of EconomyAI.dll that walk the node list of an EcoNodeRegistry (see the header for the
 * addresses). Node lookups by id (0x1980B890) and by index (0x19802CC0) are original code outside this range; they are called
 * through the aliases below with the registry (or the list) as ecx, as the original does.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeGroup.hpp"
#include "engine/economyai/nodes/EcoNodeKind.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

namespace {

/* 0x1980B890 (thiscall, ret 4, ecx = registry): the node whose id equals the argument, NULL when none. */
using FindNodeByIdFn = EcoNode *(CC_THISCALL *)(EcoNodeRegistry *, int32_t);

EcoNode *FindNodeById(EcoNodeRegistry *registry, int32_t id)
{
    return reinterpret_cast<FindNodeByIdFn>(0x1980B890u)(registry, id);
}

/* 0x19802CC0 (thiscall, ret 4, ecx = list): the node whose index field equals the argument, NULL when none. */
using FindNodeByIndexFn = EcoNode *(CC_THISCALL *)(EcoNodeList *, int32_t);

EcoNode *FindNodeByIndex(EcoNodeList *list, int32_t index)
{
    return reinterpret_cast<FindNodeByIndexFn>(0x19802CC0u)(list, index);
}

} /* namespace */

/* 0x1980F5B0 (thiscall, ret 8):
 *   node = FindNodeById(a1); if (!node) return 0; switch (node->kind - 2) (unsigned, 0..6; else return 0) through the table at
 *   0x1980F6C4: kind 2: if (stateFlag == 3) return 1 (nothing written), else field5C = v; kind 3: state58 = v; kind 4: field38 = v;
 *   kind 5: linkedId = 0, state48 = v; kind 6: state44 = v; kind 7: field6C = v; kind 8: linkedId = 0, field34 = v; return 1.
 *   v = 1 when the flag byte is 0, else 2. */
bool EcoNodeRegistry::SetNodeStateFromFlag(int32_t id, uint8_t flag)
{
    EcoNode *node = FindNodeById(this, id);
    if (node == nullptr)
        return false;
    const int32_t value = flag == 0 ? 1 : 2;
    switch (node->kind) {
    case 2:
        if (node->stateFlag == 3)
            return true;
        node->field5C = value;
        return true;
    case 3:
        node->state58 = value;
        return true;
    case 4:
        node->field38 = value;
        return true;
    case 5:
        node->linkedId = 0;
        node->state48 = value;
        return true;
    case 6:
        node->state44 = value;
        return true;
    case 7:
        node->field6C = value;
        return true;
    case 8:
        node->linkedId = 0;
        node->field34 = value;
        return true;
    default:
        return false;
    }
}

/* 0x1980F6E0 (thiscall, ret 0x18):
 *   for each node: if kind == B and linkedId == a1 and field3C == a2 and field2C == a3 and field30 == a4 and field34 == a5
 *   and field38 == a6: return field40 == 0 ? 0 : node->id (the loop ends there). Else 0. */
int32_t EcoNodeRegistry::FindIdOfKindBNode(int32_t linkedId, int32_t field3C, int32_t field2C, int32_t field30, int32_t field34, int32_t field38)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoNode *node = FindNodeByIndex(nodes, index);
        if (node->kind != EcoNodeKindB || node->linkedId != linkedId || node->field3C != field3C || node->field2C != field2C ||
            node->field30 != field30 || node->field34 != field34 || node->field38 != field38)
            continue;
        return node->field40 == 0 ? 0 : node->id;
    }
    return 0;
}

/* 0x1980F760 (thiscall, ret 4): node = FindNodeById(id); kind A or B: stateFlag = 1 and return state44; else 0. */
int32_t EcoNodeRegistry::ReadNodeReference(int32_t id)
{
    EcoNode *node = FindNodeById(this, id);
    if (node == nullptr)
        return 0;
    if (node->kind == EcoNodeKindB || node->kind == EcoNodeKindA) {
        node->stateFlag = 1;
        return node->state44;
    }
    return 0;
}

/* 0x1980F7A0 (thiscall, ret 4): for each node of kind A or B, the zero-terminated idListHead array is searched for the id. */
bool EcoNodeRegistry::ContainsIdInIdLists(int32_t id)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoNode *node = FindNodeByIndex(nodes, index);
        if (node->kind != EcoNodeKindB && node->kind != EcoNodeKindA)
            continue;
        for (const int32_t *slot = &node->idListHead; *slot != 0; ++slot) {
            if (*slot == id)
                return true;
        }
    }
    return false;
}

/* 0x1980F820 (thiscall, ret 4):
 *   node = FindNodeById(a1); if (!node) return 0; if (node->kind != B) return a1; id = a1;
 *   loop: next = FindNodeById(node->linkedId); if (!next) return id; id = next->id; if (next->kind != B) return id; node = next. */
int32_t EcoNodeRegistry::FollowKindBChainId(int32_t id)
{
    EcoNode *node = FindNodeById(this, id);
    if (node == nullptr)
        return 0;
    if (node->kind != EcoNodeKindB)
        return id;
    int32_t resultId = id;
    for (;;) {
        EcoNode *next = FindNodeById(this, node->linkedId);
        if (next == nullptr)
            return resultId;
        resultId = next->id;
        if (next->kind != EcoNodeKindB)
            return resultId;
        node = next;
    }
}

/* 0x1980F540 (thiscall, ret 4): see the header. */
int32_t EcoNodeRegistry::ClassifyNodeReference(int32_t id)
{
    EcoNode *node = FindNodeById(this, id);
    if (node == nullptr)
        return 1;
    if (node->kind == EcoNodeKindB) {
        if (node->state44 != 0)
            return 2;
        return node->group48->mode24 == 3 ? 1 : 0;
    }
    if (node->kind == EcoNodeKindA) {
        if (node->state44 != 0)
            return 2;
        EcoNodeGroup *group = node->group64;
        if (group == nullptr)
            return 0;
        return group->mode24 == 3 ? 1 : 0;
    }
    return 0;
}

/* 0x1980F8D0 (thiscall, ret 0): walks the list from its head by next; true on the first node of kind 7. */
bool EcoNodeRegistry::ContainsKindSevenNode()
{
    for (EcoNode *node = nodes->head; node != nullptr; node = node->next) {
        if (node->kind == EcoNodeKindSeven)
            return true;
    }
    return false;
}

/* 0x1980F900 (thiscall, ret 0x10; the second argument is not read):
 *   node = FindNodeById(nodeId); if (!node || node->kind != A) return false;
 *   child = FindNodeById(node->linkedId); if (!child || child->kind != 7) return false;
 *   child->field5C = a3; child->field60 = a4; return true. */
bool EcoNodeRegistry::SetFieldsOfKindSevenChild(int32_t nodeId, int32_t unusedArgument, int32_t value5C, int32_t value60)
{
    (void)unusedArgument;
    EcoNode *node = FindNodeById(this, nodeId);
    if (node == nullptr || node->kind != EcoNodeKindA)
        return false;
    EcoNode *child = FindNodeById(this, node->linkedId);
    if (child == nullptr || child->kind != EcoNodeKindSeven)
        return false;
    child->field5C = value5C;
    child->field60 = value60;
    return true;
}

/* 0x1980FC30 (thiscall, ret 4): false when a kind-B node has linkedId == the argument, state44 == 0 and field40 == 0. */
bool EcoNodeRegistry::NoUnclaimedKindBNodeWith(int32_t linkedId)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoNode *node = FindNodeByIndex(nodes, index);
        if (node->kind == EcoNodeKindB && node->linkedId == linkedId && node->state44 == 0 && node->field40 == 0)
            return false;
    }
    return true;
}

/* 0x1980FC80 (thiscall, ret 4): kind B with linkedId == the argument gets stateFlag 3. The original reads state44 and
 * discards it; that read has no effect and is not repeated. */
bool EcoNodeRegistry::MarkKindBNodesWithLinkedId(int32_t linkedId)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoNode *node = FindNodeByIndex(nodes, index);
        if (node->kind == EcoNodeKindB && node->linkedId == linkedId)
            node->stateFlag = 3;
    }
    return true;
}

/* 0x1980FCD0 (thiscall, ret 4): the first kind-C node with field2C == the argument; NULL when none. */
EcoNode *EcoNodeRegistry::FindKindCNodeByField2C(int32_t key)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoNode *node = FindNodeByIndex(nodes, index);
        if (node->kind == EcoNodeKindC && node->field2C == key)
            return node;
    }
    return nullptr;
}

/* ---- thunks: original calling convention and ret N; S4R_NO_TAIL_JUMP keeps the call a call ---- */

bool CC_THISCALL S4R_EcoNodeRegistry_SetNodeStateFromFlag(EcoNodeRegistry *self, int32_t id, uint8_t flag)
{
    const bool result = self->SetNodeStateFromFlag(id, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeRegistry_FindIdOfKindBNode(EcoNodeRegistry *self, int32_t linkedId, int32_t field3C, int32_t field2C, int32_t field30, int32_t field34, int32_t field38)
{
    const int32_t result = self->FindIdOfKindBNode(linkedId, field3C, field2C, field30, field34, field38);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeRegistry_ReadNodeReference(EcoNodeRegistry *self, int32_t id)
{
    const int32_t result = self->ReadNodeReference(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeRegistry_ContainsIdInIdLists(EcoNodeRegistry *self, int32_t id)
{
    const bool result = self->ContainsIdInIdLists(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeRegistry_FollowKindBChainId(EcoNodeRegistry *self, int32_t id)
{
    const int32_t result = self->FollowKindBChainId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeRegistry_ClassifyNodeReference(EcoNodeRegistry *self, int32_t id)
{
    const int32_t result = self->ClassifyNodeReference(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeRegistry_ContainsKindSevenNode(EcoNodeRegistry *self)
{
    const bool result = self->ContainsKindSevenNode();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeRegistry_SetFieldsOfKindSevenChild(EcoNodeRegistry *self, int32_t nodeId, int32_t unusedArgument, int32_t value5C, int32_t value60)
{
    const bool result = self->SetFieldsOfKindSevenChild(nodeId, unusedArgument, value5C, value60);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeRegistry_NoUnclaimedKindBNodeWith(EcoNodeRegistry *self, int32_t linkedId)
{
    const bool result = self->NoUnclaimedKindBNodeWith(linkedId);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeRegistry_MarkKindBNodesWithLinkedId(EcoNodeRegistry *self, int32_t linkedId)
{
    const bool result = self->MarkKindBNodesWithLinkedId(linkedId);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoNode *CC_THISCALL S4R_EcoNodeRegistry_FindKindCNodeByField2C(EcoNodeRegistry *self, int32_t key)
{
    EcoNode *result = self->FindKindCNodeByField2C(key);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
