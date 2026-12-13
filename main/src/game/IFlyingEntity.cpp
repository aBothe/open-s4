/**
 * @file IFlyingEntity.cpp
 * @brief IFlyingEntity (RTTI interface, vtable 0x5CB9BC; the flying entity's own part of its object: a guess for the layout, the passenger list at +0x60, the flags word at +0x50), not a class of the original's own code
 * @details
 *   `src/game/IFlyingEntity.cpp` (with `IFlyingEntity.hpp`)
 *   AddPassenger (0x470230, thiscall, ret 4, bool; takes a settler on board: the list insert 0x4705E0 is the msvc6 `Vector::InsertN`, the walk is released 0x526040, the cell word 0x681E08 is cleared, field14 gets 0x8000)
 *   rebuilt (hook)
 *   The original's EH frame (fs:[0], handler 0x5B4538) has no try block and its one cleanup (0x46FAE0) is a bare ret, so the rebuild has no frame; an exception from the insert still propagates. Checked: checkrets 2185 hooks, 0 mismatches; a direct load (10 s): 2185 of 2185 installed, normal exit. The function did not log in that load, so it is verified by reading and the stack check only.
 */

/* game/IFlyingEntity.cpp - IFlyingEntity::AddPassenger (0x470230): the flying entity takes a settler on board.
   The original has an EH frame (fs:[0], handler 0x5B4538) with no try block; its only cleanup (state 0, while the list
   inserts) is 0x46FAE0, a bare ret, so the rebuilt function has no frame. An exception from the insert still propagates. */
#include "msvc6.h"
#include "game/IFlyingEntity.hpp"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"
#include "game/movement/CWalking.hpp"

namespace game::simulation {

/* 0x470230 (thiscall; see IFlyingEntity.hpp) */
bool IFlyingEntity::AddPassenger(uint32_t id)
{
    ObjectBase *settler = g_objects[id];
    if (settler == nullptr || settler->kind != ObjectKind::Settler || ((uint32_t)settler->field14 & 0x4000000u) != 0)
        return false;

    /* the list search: an entry with this id stops the insert (the loop of the original reads the count as (last - first) / 12) */
    bool listed = false;
    unsigned count = passengers.Size();
    for (unsigned i = 0; i < count; i++) {
        if (passengers.first[i].id == id) {
            listed = true;
            break;
        }
    }
    if (!listed) {
        FlyingPassenger entry;
        entry.serial = (uint32_t)settler->serial;
        entry.id = id;
        entry.kindWord = (uint32_t)settler->word0C;
        passengers.PushBack(entry); /* 0x4705E0 (the fill insert at the end, one element) */
    }

    /* the settler leaves its walk, its cell word is cleared, and it is marked as taken (field14 bit 0x8000) */
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler)); /* 0x526040 */
    uint32_t cell = settler->CellIndex();                                                  /* 0x472930 */
    GAME_VAR(uint16_t *, 0x00681E08)[cell] = 0;
    settler->field14 = (int)((uint32_t)settler->field14 | 0x8000u);

    /* the flags word: bit 0x02 cleared, bit 0x04 set, and bit 0x08 too when the three words are zero (the original stores both) */
    uint16_t value = (uint16_t)((flags & 0xFFFDu) | 0x04u);
    flags = value;
    if (field78 == 0 && field7C == 0 && field80 == 0)
        flags = (uint16_t)(value | 0x08u);
    return true;
}

}

bool CC_THISCALL S4R_IFlyingEntity_AddPassenger(game::simulation::IFlyingEntity *self, uint32_t id)
{
    auto result = self->AddPassenger(id);
    S4R_NO_TAIL_JUMP();
    return result;
}
