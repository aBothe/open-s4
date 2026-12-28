/* config/ConfigSection_Destruct.cpp - the body of ConfigSection's destructor (0x595610, thiscall, no arguments, plain ret).
 *
 * The original, in order:
 *   1. every key node, from the first to the head: when its variable is not null and the variable's valid byte is 0, the variable
 *      is deleted through its virtual slot 9 (the deleting destructor, flags 1) and the node's value is cleared. Variables that were
 *      registered statically (valid byte 1) are kept.
 *   2. the key map is erased from its first node to the head (0x599EB0: the whole map, the nodes' keys released), its head freed,
 *      and its head and size cleared.
 *   3. the shared nil node of the section key maps is released under _Lockit: its count (0xA32B74) drops, and when it reaches 0 the
 *      node (0xA32B78) is freed.
 *   4. the name (std::string at +0x00) is released.
 * The frame's unwind actions (FuncInfo 0x5BFF34: release the name, erase the key map) only run when an exception passes; they are not
 * reproduced. The name is the std::string at +0x00 (its buffer pointer at +0x04, released as in ReleaseShared).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "config/CConfigVar.hpp"
#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"

using config::CConfigVar;
using config::ConfigSection;
using ValueNode = config::CConfigManager::ValueNode;

namespace {

/* the shared nil node of the section key maps (0xA32B78) and its reference count (0xA32B74), both under _Lockit */
ValueNode *&KeyMapNilNode()
{
    return GAME_VAR(ValueNode *, EXE_ADDRESS(0x00A32B78));
}

int &KeyMapNilRefs()
{
    return GAME_VAR(int, EXE_ADDRESS(0x00A32B74));
}

ValueNode *KeyMapHead(const ConfigSection *section)
{
    return reinterpret_cast<ValueNode *>(section->keys.head);
}

/* the variable of a key node: its value holds the CConfigVar pointer as a 32-bit word */
CConfigVar *ElementOf(const ValueNode *node)
{
    return reinterpret_cast<CConfigVar *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->value)));
}

/* 0x59A020 (thiscall: ecx = the iterator; no argument; plain ret): std::map's increment of *it */
void IncrementKeyNode(ValueNode **iterator)
{
    ((void (CC_THISCALL *)(ValueNode **))EXE_ADDRESS(0x0059A020))(iterator);
}

/* 0x599EB0 (thiscall: ecx = the key map; stack: the out iterator, the first node and the last node; ret 0xC): std::map::erase(first,
 * last). Erasing from the first node to the head empties the map: the key of each node is released and the node freed. */
void EraseKeyRange(ConfigSection *section, ValueNode *first, ValueNode *last)
{
    ValueNode *out = nullptr;
    ((void (CC_THISCALL *)(void *, ValueNode **, ValueNode *, ValueNode *))EXE_ADDRESS(0x00599EB0))(&section->keys, &out, first, last);
}

} /* namespace */

/* 0x595610 (thiscall, no arguments; plain ret): the body of ConfigSection's destructor (see the file header) */
void ConfigSection::DestructBody()
{
    ValueNode *const head = KeyMapHead(this);

    /* 1. the variables the section owns (valid byte 0) are deleted through slot 9 */
    ValueNode *iterator = head->left;
    while (iterator != head) {
        if (iterator->value != 0) {
            CConfigVar *element = ElementOf(iterator);
            if (element->m_valid == 0) {
                /* virtual slot 9 of the variable: the scalar deleting destructor, flags 1 (delete the object) */
                ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(element, 9))(element, 1);
                iterator->value = 0;
            }
        }
        IncrementKeyNode(&iterator);
    }

    /* 2. the map is erased, its head freed, and its head and size cleared */
    EraseKeyRange(this, head->left, head);
    msvc6::OperatorDelete(head);
    keys.head = nullptr;
    keys.size = 0;

    /* 3. the shared nil node: its count is decreased under _Lockit; the node is freed when the count reaches 0 */
    char lock[4];
    MSVCP60_Lockit_ctor(lock);
    ValueNode *releasedNil = nullptr;
    if (--KeyMapNilRefs() == 0) {
        releasedNil = KeyMapNilNode();
        KeyMapNilNode() = nullptr;
    }
    MSVCP60_Lockit_dtor(lock);
    if (releasedNil != nullptr)
        msvc6::OperatorDelete(releasedNil);

    /* 4. the name (std::string at +0x00) is released: the buffer's count, or the buffer itself, then the fields are cleared */
    name.ReleaseShared();
}

/* hook thunk (thiscall, no arguments, plain ret) */
void CC_THISCALL S4R_ConfigSection_DestructBody(ConfigSection *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}
