/*
 * EcoNodeIndexView.cpp - the functions of EcoNodeIndexView (see EcoNodeIndexView.hpp). Each body follows its listing; the thunks
 * at the bottom keep each original entry's calling convention and ret size.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoNodeIndexView.hpp"

namespace engine {
namespace economyai {

namespace {

/* the +0x10 word of a list element, read as the pointer of the node it links to */
EcoNode *NodeOfWord(int32_t word)
{
    return reinterpret_cast<EcoNode *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

/* +0x1C of a node is four bytes the node does not name; the original reads and writes it as one dword */
int32_t &Unknown1COf(EcoNode *node)
{
    return *reinterpret_cast<int32_t *>(node->unknown1C);
}

} /* namespace */

/* 0x1980A560 (thiscall, one argument: id; ret 4; returns eax). The position is id - idBase; when it is past the end of the list
 * and the list is not empty, the last position is used. Then the list is read backwards, one position at a time, until an
 * element with the id is found (its +0x10 word is returned) or position 0 has been read. */
EcoNode *EcoNodeIndexView::LinkedNodeOfId(int32_t id) const
{
    int32_t position = id - idBase;
    const int32_t count = nodes->count;
    if (count <= position && count > 0)
        position = count - 1;

    EcoNode *node = reinterpret_cast<EcoNode *>(nodes->FindByIndex(position));
    if (node == nullptr)
        return nullptr;
    for (;;) {
        if (node->id == id)
            return NodeOfWord(node->kind);
        if (position <= 0)
            return nullptr;
        --position;
        node = reinterpret_cast<EcoNode *>(nodes->FindByIndex(position));
    }
}

/* 0x1980A3A0 (thiscall, three arguments: id, firstOut, secondOut; ret 0xC; returns al). */
bool EcoNodeIndexView::FindNodeWords(int32_t id, int32_t *firstOut, int32_t *secondOut) const
{
    EcoNode *node = LinkedNodeOfId(id);
    if (node != nullptr) {
        *firstOut = node->kind;
        *secondOut = node->stateFlag;
        return true;
    }
    *firstOut = 0;
    *secondOut = 0;
    return false;
}

/* 0x1980A3E0 (thiscall, two arguments: id, value; ret 8). */
void EcoNodeIndexView::SetNodeUnknown1C(int32_t id, int32_t value) const
{
    EcoNode *node = LinkedNodeOfId(id);
    if (node != nullptr)
        Unknown1COf(node) = value;
}

/* 0x1980A400 (thiscall, three arguments: id, lowOut, highOut; ret 0xC; returns eax). */
int32_t EcoNodeIndexView::FindNodePackedLinkedId(int32_t id, int32_t *lowOut, int32_t *highOut) const
{
    EcoNode *node = LinkedNodeOfId(id);
    if (node == nullptr)
        return 0;
    const int32_t linked = node->linkedId;
    *lowOut = static_cast<int32_t>(static_cast<uint32_t>(linked) & 0xFFFFu);
    *highOut = linked >> 16;
    return linked;
}

/* 0x1980A440 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNodeIndexView::LinkedIdOfNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->linkedId : 0;
}

/* 0x1980A460 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNodeIndexView::Unknown1COfNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? Unknown1COf(node) : 0;
}

/* 0x1980A480 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNodeIndexView::Field2COfNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->field2C : 0;
}

/* 0x1980A4A0 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNodeIndexView::IdOfLinkedNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->id : 0;
}

/* ---- thunks: original calling conventions and ret sizes ---- */

EcoNode *CC_THISCALL S4R_EcoNodeIndexView_LinkedNodeOfId(EcoNodeIndexView *self, int32_t id)
{
    EcoNode *result = self->LinkedNodeOfId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNodeIndexView_FindNodeWords(EcoNodeIndexView *self, int32_t id, int32_t *firstOut, int32_t *secondOut)
{
    const bool found = self->FindNodeWords(id, firstOut, secondOut);
    S4R_NO_TAIL_JUMP();
    return found;
}

void CC_THISCALL S4R_EcoNodeIndexView_SetNodeUnknown1C(EcoNodeIndexView *self, int32_t id, int32_t value)
{
    self->SetNodeUnknown1C(id, value);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoNodeIndexView_FindNodePackedLinkedId(EcoNodeIndexView *self, int32_t id, int32_t *lowOut,
                                                                 int32_t *highOut)
{
    const int32_t result = self->FindNodePackedLinkedId(id, lowOut, highOut);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeIndexView_LinkedIdOfNode(EcoNodeIndexView *self, int32_t id)
{
    const int32_t result = self->LinkedIdOfNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeIndexView_Unknown1COfNode(EcoNodeIndexView *self, int32_t id)
{
    const int32_t result = self->Unknown1COfNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeIndexView_Field2COfNode(EcoNodeIndexView *self, int32_t id)
{
    const int32_t result = self->Field2COfNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNodeIndexView_IdOfLinkedNode(EcoNodeIndexView *self, int32_t id)
{
    const int32_t result = self->IdOfLinkedNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
