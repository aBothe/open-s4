/*
 * EcoNodeIndexView.hpp - the object whose first functions (0x1980A560 and 0x1980A3A0..0x1980A4A0) search an EcoNodeList by id.
 * The class and the member names are guesses: the object is the one that EcoSectorPlanner's BuildKindRecords passes as `this`
 * to 0x1980A560 (its context->valueTwo), and its layout is known only from those functions: +0x08 is the EcoNodeList that is
 * searched, +0x10 is the id base that is subtracted from the id argument to get the list position.
 * The list elements are EcoNode records; a matching element's +0x10 word is read as the pointer of another EcoNode, and the
 * accessors below read that node's fields. Names of those fields are those of EcoNode.hpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONODEINDEXVIEW_HPP
#define S4R_ENGINE_ECONOMYAI_ECONODEINDEXVIEW_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

class EcoNodeIndexView {
public:
    /* 0x1980A560 (thiscall, one argument: id; ret 4; returns eax). Searches the list from the position id - idBase (clamped to
     * the last position when it is past the end; kept as the original clamps it) backwards to position 0, and returns the
     * +0x10 word of the first element whose id is the argument, as a pointer. Returns null when no element matches. */
    EcoNode *LinkedNodeOfId(int32_t id) const;

    /* 0x1980A3A0 (thiscall, three arguments: id, firstOut, secondOut; ret 0xC; returns al). When a node is found, stores its
     * kind (+0x10) and stateFlag (+0x14) through the out pointers and returns true; else stores 0 in both and returns false. */
    bool FindNodeWords(int32_t id, int32_t *firstOut, int32_t *secondOut) const;

    /* 0x1980A3E0 (thiscall, two arguments: id, value; ret 8). Stores value at +0x1C of the found node, if there is one. */
    void SetNodeUnknown1C(int32_t id, int32_t value) const;

    /* 0x1980A400 (thiscall, three arguments: id, lowOut, highOut; ret 0xC; returns eax). When a node is found, stores the low
     * 16 bits of its linkedId (+0x20, zero-extended) through lowOut and linkedId >> 16 (arithmetic) through highOut, and
     * returns linkedId. Returns 0 when no node is found (the out pointers are not written then). */
    int32_t FindNodePackedLinkedId(int32_t id, int32_t *lowOut, int32_t *highOut) const;

    /* 0x1980A440 (thiscall, one argument: id; ret 4; returns eax): linkedId (+0x20) of the found node, else 0. */
    int32_t LinkedIdOfNode(int32_t id) const;

    /* 0x1980A460 (thiscall, one argument: id; ret 4; returns eax): +0x1C of the found node, else 0. */
    int32_t Unknown1COfNode(int32_t id) const;

    /* 0x1980A480 (thiscall, one argument: id; ret 4; returns eax): +0x2C of the found node, else 0. */
    int32_t Field2COfNode(int32_t id) const;

    /* 0x1980A4A0 (thiscall, one argument: id; ret 4; returns eax): the id (+0x0C) of the found node, else 0. */
    int32_t IdOfLinkedNode(int32_t id) const;

    uint8_t unknownAt00[8];    /* +0x00..+0x07: not read by the functions above */
    EcoNodeList *nodes;        /* +0x08: the list that LinkedNodeOfId searches */
    uint8_t unknownAt0C[4];    /* +0x0C..+0x0F: not read by the functions above */
    int32_t idBase;            /* +0x10: subtracted from the id to get the list position */
};

static_assert(offsetof(EcoNodeIndexView, nodes) == 0x08, "EcoNodeIndexView::nodes");
static_assert(offsetof(EcoNodeIndexView, idBase) == 0x10, "EcoNodeIndexView::idBase");

/* hook thunks (defined in EcoNodeIndexView.cpp) */
EcoNode *CC_THISCALL S4R_EcoNodeIndexView_LinkedNodeOfId(EcoNodeIndexView *self, int32_t id);
bool CC_THISCALL S4R_EcoNodeIndexView_FindNodeWords(EcoNodeIndexView *self, int32_t id, int32_t *firstOut, int32_t *secondOut);
void CC_THISCALL S4R_EcoNodeIndexView_SetNodeUnknown1C(EcoNodeIndexView *self, int32_t id, int32_t value);
int32_t CC_THISCALL S4R_EcoNodeIndexView_FindNodePackedLinkedId(EcoNodeIndexView *self, int32_t id, int32_t *lowOut,
                                                                 int32_t *highOut);
int32_t CC_THISCALL S4R_EcoNodeIndexView_LinkedIdOfNode(EcoNodeIndexView *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeIndexView_Unknown1COfNode(EcoNodeIndexView *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeIndexView_Field2COfNode(EcoNodeIndexView *self, int32_t id);
int32_t CC_THISCALL S4R_EcoNodeIndexView_IdOfLinkedNode(EcoNodeIndexView *self, int32_t id);

} /* namespace economyai */
} /* namespace engine */

#endif
