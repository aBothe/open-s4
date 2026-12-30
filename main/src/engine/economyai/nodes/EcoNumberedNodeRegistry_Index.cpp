/*
 * EcoNumberedNodeRegistry_Index.cpp - the lookups of EcoNumberedNodeRegistry by node number, through numberNodes
 * (0x1980A560, 0x1980A3A0..0x1980A4A0). The thunks keep each original entry's calling convention and ret size.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"

namespace engine::economyai {

namespace {

/* the +0x10 word of a list element, read as the pointer of the node it links to */
EcoNode *NodeOfWord(int32_t word)
{
    return reinterpret_cast<EcoNode *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

} /* namespace */

/* 0x1980A560 (thiscall, one argument: id; ret 4; returns eax). The position is id - firstNumber; when it is past the end of the list
 * and the list is not empty, the last position is used. Then the list is read backwards, one position at a time, until an
 * element with the id is found (its +0x10 word is returned) or position 0 has been read. */
EcoNode *EcoNumberedNodeRegistry::LinkedNodeOfId(int32_t id) const
{
    int32_t position = id - firstNumber;
    const int32_t count = numberNodes->count;
    if (count <= position && count > 0)
        position = count - 1;

    EcoNode *node = reinterpret_cast<EcoNode *>(numberNodes->FindByIndex(position));
    if (node == nullptr)
        return nullptr;
    for (;;) {
        if (node->id == id)
            return NodeOfWord(node->kind);
        if (position <= 0)
            return nullptr;
        --position;
        node = reinterpret_cast<EcoNode *>(numberNodes->FindByIndex(position));
    }
}

/* 0x1980A3A0 (thiscall, three arguments: id, firstOut, secondOut; ret 0xC; returns al). */
bool EcoNumberedNodeRegistry::FindNodeWords(int32_t id, int32_t *firstOut, int32_t *secondOut) const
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

/* 0x1980A440 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNumberedNodeRegistry::LinkedIdOfNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->linkedId : 0;
}

/* 0x1980A480 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNumberedNodeRegistry::Field2COfNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->field2C : 0;
}

/* 0x1980A4A0 (thiscall, one argument: id; ret 4; returns eax). */
int32_t EcoNumberedNodeRegistry::IdOfLinkedNode(int32_t id) const
{
    EcoNode *node = LinkedNodeOfId(id);
    return node != nullptr ? node->id : 0;
}

/* ---- thunks: original calling conventions and ret sizes ---- */

EcoNode *CC_THISCALL S4R_EcoNumberedNodeRegistry_LinkedNodeOfId(EcoNumberedNodeRegistry *self, int32_t id)
{
    EcoNode *result = self->LinkedNodeOfId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoNumberedNodeRegistry_FindNodeWords(EcoNumberedNodeRegistry *self, int32_t id, int32_t *firstOut, int32_t *secondOut)
{
    const bool found = self->FindNodeWords(id, firstOut, secondOut);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_LinkedIdOfNode(EcoNumberedNodeRegistry *self, int32_t id)
{
    const int32_t result = self->LinkedIdOfNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_Field2COfNode(EcoNumberedNodeRegistry *self, int32_t id)
{
    const int32_t result = self->Field2COfNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoNumberedNodeRegistry_IdOfLinkedNode(EcoNumberedNodeRegistry *self, int32_t id)
{
    const int32_t result = self->IdOfLinkedNode(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
