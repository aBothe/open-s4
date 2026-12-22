/**
 * @file CBuildingSupplyPriority_Dump.cpp
 * @brief CBuildingSupplyPriority: the debug dump (0x488630, virtual slot 1; thiscall, one argument: the stream; ret 4)
 * @details
 *   The output is one line of numbers. Each item is written as a space, the value, and a space:
 *     1. the stamp of the object (ObjectBase::WriteStamp, 0x408740: the object's slot 0 value, as unsigned, with spaces)
 *     2. the unsigned literal 1
 *     3. the element count of the table (the map at +4, its size at +0x10)
 *     then, for each element of the table in key order (its key as int):
 *       the key, the element count of its inner map, and for each inner element in key order its key and its priority.
 *   The walk goes through the tree's successor increments of the original (0x48E240 for the table, 0x48E1E0 for the inner
 *   maps), kept as original calls. The map's head is the header node: head->left is the first element, and the walk ends
 *   at head.
 */
#include "s4.h"
#include "msvc6_stream.h"
#include "game/objects/ObjectBase.hpp"
#include "game/ecosector/supply/CBuildingSupplyPriority.hpp"

namespace game::ecosector::supply {

/* the successor of a node of the table (0x48E240, thiscall, the iterator's address in ecx; ret 0): not rebuilt */
#define ORIG_48E240_Increment ((void (CC_THISCALL *)(SupplyKindTableNode **))0x0048E240)
/* the successor of a node of an inner map (0x48E1E0, thiscall, the iterator's address in ecx; ret 0): not rebuilt */
#define ORIG_48E1E0_Increment ((void (CC_THISCALL *)(SupplyKindNode **))0x0048E1E0)

/* 0x488630 (thiscall, one argument: the stream; ret 4; virtual slot 1). See the file's comment. */
void CBuildingSupplyPriority::Dump(msvc6::OStream &os)
{
    reinterpret_cast<game::simulation::ObjectBase *>(this)->WriteStamp(os);
    os << ' ' << 1u << ' ';
    os << ' ' << static_cast<int>(Table().map.size) << ' ';

    SupplyKindTableNode *const head = Table().map.head;
    for (SupplyKindTableNode *outer = head->left; outer != head; ORIG_48E240_Increment(&outer)) {
        os << ' ' << outer->value.kind << ' ';
        CSupplyKindMap &inner = outer->value.priorities;
        os << ' ' << static_cast<int>(inner.map.size) << ' ';

        SupplyKindNode *const innerHead = inner.map.head;
        for (SupplyKindNode *it = innerHead->left; it != innerHead; ORIG_48E1E0_Increment(&it)) {
            os << ' ' << it->value.kind << ' ';
            os << ' ' << it->value.priority << ' ';
        }
    }
}

} /* namespace game::ecosector::supply */

/* 0x488630 hook entry (thiscall, one argument; ret 4) */
void CC_THISCALL S4R_CBuildingSupplyPriority_Dump(game::ecosector::supply::CBuildingSupplyPriority *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
