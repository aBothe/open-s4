/*
 * EcoNodeRegistry.hpp - the object that owns an EcoNodeList (EconomyAI.dll, image base 0x19800000). The class name and the
 * member names are guesses from the functions below; the object's +0x00 is not used by them.
 *
 * Ported here (original address, convention, ret N):
 *   0x1980F5B0 SetNodeStateFromFlag         thiscall, ret 8
 *   0x1980F6E0 FindIdOfKindBNode            thiscall, ret 0x18
 *   0x1980F760 ReadNodeReference            thiscall, ret 4
 *   0x1980F7A0 ContainsIdInIdLists          thiscall, ret 4
 *   0x1980F820 FollowKindBChainId           thiscall, ret 4
 *   0x1980F540 ClassifyNodeReference        thiscall, ret 4
 *   0x1980F8D0 ContainsKindSevenNode        thiscall, ret 0
 *   0x1980F900 SetFieldsOfKindSevenChild    thiscall, ret 0x10
 *   0x1980FC30 NoUnclaimedKindBNodeWith     thiscall, ret 4
 *   0x1980FC80 MarkKindBNodesWithLinkedId   thiscall, ret 4
 *   0x1980FCD0 FindKindCNodeByField2C       thiscall, ret 4
 *   0x1980A020 FindNodeByField2CAndId       thiscall, ret 0xC (EcoNodeRegistry_FieldSearch.cpp)
 *   0x1980A5C0 FindNodeByField18            thiscall, ret 8 (EcoNodeRegistry_Field18Search.cpp)
 * Calls into original code outside this range go through the aliases in EcoNodeRegistry.cpp (0x1980B890, 0x19802CC0).
 */
#ifndef S4R_ECONOMYAI_ECONODEREGISTRY_HPP
#define S4R_ECONOMYAI_ECONODEREGISTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoNodeRegistry {
public:
    /* 0x1980F5B0 (thiscall, ret 8): finds the node by id; kinds 2..8 get a state of 1 (flag 0) or 2 (flag != 0) in the field
     * of the kind (kinds 5 and 8 also clear linkedId). Returns false for a missing node or another kind. */
    bool SetNodeStateFromFlag(int32_t id, uint8_t flag);
    /* 0x1980F6E0 (thiscall, ret 0x18): the id of the kind-B node whose linkedId and four fields equal the arguments and whose
     * field40 is set; 0 when there is none or field40 is 0. The argument names are guesses from the comparisons. */
    int32_t FindIdOfKindBNode(int32_t linkedId, int32_t field3C, int32_t field2C, int32_t field30, int32_t field34, int32_t field38);
    /* 0x1980F760 (thiscall, ret 4): for kinds A and B sets stateFlag to 1 and returns state44; 0 for other nodes and missing ids. */
    int32_t ReadNodeReference(int32_t id);
    /* 0x1980F7A0 (thiscall, ret 4): true when a node of kind A or B lists the id in its zero-terminated idListHead array. */
    bool ContainsIdInIdLists(int32_t id);
    /* 0x1980F820 (thiscall, ret 4): follows linkedId from a kind-B node while the next node is kind B; returns the id of the
     * last node reached. 0 when the first node is missing, the argument itself when it is not kind B. */
    int32_t FollowKindBChainId(int32_t id);
    /* 0x1980F540 (thiscall, ret 4): 1 when the node is missing, 2 when state44 is set (kinds A, B), 1 when the group's mode24 is 3,
     * else 0. A kind-A node's group is group64, a kind-B node's group is group48 (dereferenced without a check, as the original). */
    int32_t ClassifyNodeReference(int32_t id);
    /* 0x1980F8D0 (thiscall, ret 0): true when a node of kind 7 is in the list. */
    bool ContainsKindSevenNode();
    /* 0x1980F900 (thiscall, ret 0x10): for the node with the given id of kind A, sets field5C and field60 of its linkedId node when that
     * node is kind 7; the second argument is not read by the original. */
    bool SetFieldsOfKindSevenChild(int32_t nodeId, int32_t unusedArgument, int32_t value5C, int32_t value60);
    /* 0x1980FC30 (thiscall, ret 4): false when a kind-B node with linkedId == the argument has state44 0 and field40 0; else true. */
    bool NoUnclaimedKindBNodeWith(int32_t linkedId);
    /* 0x1980FC80 (thiscall, ret 4): stateFlag becomes 3 for every kind-B node with linkedId == the argument; always true. */
    bool MarkKindBNodesWithLinkedId(int32_t linkedId);
    /* 0x1980FCD0 (thiscall, ret 4): the first kind-C node whose field2C equals the argument, or NULL. */
    EcoNode *FindKindCNodeByField2C(int32_t key);
    /* 0x1980A020 (thiscall, three arguments: key, out pointer, id; ret 0xC; returns al): the node whose field2C is the key (or a
     * decimal prefix of it) with the id check, searched through the child lists at +0x30 of the matching nodes. The out pointer
     * receives the node found; see EcoNodeRegistry_FieldSearch.cpp for the order of the tests. */
    bool FindNodeByField2CAndId(int32_t key, EcoNode **foundNode, int32_t id);
    /* 0x19809F70 (thiscall, two arguments: key, id; ret 8; returns eax): field18 of the node FindNodeByField2CAndId finds for
     * (key, id), 0 when none matches. */
    int32_t FindField18ByKeyAndId(int32_t key, int32_t id);
    /* 0x19809FC0 (thiscall, two arguments: node, key; ret 8; returns al): appends node to the child list of the node that the
     * search for key leaves, or to the registry list; false when the search with id 0 succeeds. */
    bool AppendNodeUnlessKeyFound(EcoListNode *node, int32_t key);
    /* 0x1980A110 (thiscall, two arguments: key, parent; ret 8): removes the nodes of the registry list (parent null) or of the
     * child list of parent that match key (any node when key is 0), after removing their own matching children recursively.
     * See EcoNodeRegistry_Remove.cpp. */
    void RemoveMatchingNodes(int32_t key, EcoNode *parent);
    /* 0x1980A5C0 (thiscall, two arguments: key, node; ret 8; returns the node or null): the first node whose field18 is the key,
     * searched depth first in the children (field30 list) of node; with node null, over the registry list. See
     * EcoNodeRegistry_Field18Search.cpp. */
    EcoNode *FindNodeByField18(int32_t key, EcoNode *node);

    int32_t unknown00; /* +0x00: not read by the ported functions */
    /* +0x04: the list of nodes the functions walk */
    EcoNodeList *nodes;
};

static_assert(offsetof(EcoNodeRegistry, nodes) == 0x04, "EcoNodeRegistry::nodes");

} /* namespace engine::economyai */

/* thunks: the original calling convention and ret N of each entry, one per ported function */
namespace engine::economyai {
bool CC_THISCALL S4R_EcoNodeRegistry_SetNodeStateFromFlag(EcoNodeRegistry *self, int32_t id, uint8_t flag);
int32_t CC_THISCALL S4R_EcoNodeRegistry_FindIdOfKindBNode(EcoNodeRegistry *self, int32_t linkedId, int32_t field3C, int32_t field2C, int32_t field30, int32_t field34, int32_t field38);
int32_t CC_THISCALL S4R_EcoNodeRegistry_ReadNodeReference(EcoNodeRegistry *self, int32_t id);
bool CC_THISCALL S4R_EcoNodeRegistry_ContainsIdInIdLists(EcoNodeRegistry *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeRegistry_FollowKindBChainId(EcoNodeRegistry *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeRegistry_ClassifyNodeReference(EcoNodeRegistry *self, int32_t id);
bool CC_THISCALL S4R_EcoNodeRegistry_ContainsKindSevenNode(EcoNodeRegistry *self);
bool CC_THISCALL S4R_EcoNodeRegistry_SetFieldsOfKindSevenChild(EcoNodeRegistry *self, int32_t nodeId, int32_t unusedArgument, int32_t value5C, int32_t value60);
bool CC_THISCALL S4R_EcoNodeRegistry_NoUnclaimedKindBNodeWith(EcoNodeRegistry *self, int32_t linkedId);
bool CC_THISCALL S4R_EcoNodeRegistry_MarkKindBNodesWithLinkedId(EcoNodeRegistry *self, int32_t linkedId);
EcoNode *CC_THISCALL S4R_EcoNodeRegistry_FindKindCNodeByField2C(EcoNodeRegistry *self, int32_t key);
bool CC_THISCALL S4R_EcoNodeRegistry_FindNodeByField2CAndId(EcoNodeRegistry *self, int32_t key, EcoNode **foundNode, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeRegistry_FindField18ByKeyAndId(EcoNodeRegistry *self, int32_t key, int32_t id);
bool CC_THISCALL S4R_EcoNodeRegistry_AppendNodeUnlessKeyFound(EcoNodeRegistry *self, EcoListNode *node, int32_t key);
void CC_THISCALL S4R_EcoNodeRegistry_RemoveMatchingNodes(EcoNodeRegistry *self, int32_t key, EcoNode *parent);
EcoNode *CC_THISCALL S4R_EcoNodeRegistry_FindNodeByField18(EcoNodeRegistry *self, int32_t key, EcoNode *node);
} /* namespace engine::economyai */

#endif
