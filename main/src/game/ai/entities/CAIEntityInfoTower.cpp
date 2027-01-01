/**
 * @file CAIEntityInfoTower.cpp
 * @brief CAIEntityInfoTower (namespace game::ai)
 * @details
 *   CAIEntityInfoTower (CAIEntityInfoTower.hpp), the tower's AI entity info (0x14 bytes): the factory Create (0x507F50, cdecl; kind 0
 *   gets a new object, other kinds NULL) and the scalar deleting destructor (0x507FD0, slot 0). The original constructor 0x507FB0
 *   and base body 0x507FF0 are replaced by the C++ constructor (the member initialisers) and the compiler's vtable store.
 *   The holder setter 0x507F10 (not rebuilt) is the only caller of Create. Checked: the build and checkrets only; not run in game.
 */

/* game/ai/CAIEntityInfoTower.cpp - CAIEntityInfoTower: the factory (0x507F50) and the scalar deleting destructor (0x507FD0) */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/entities/CAIEntityInfoEx.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

/* the original functions called by AttachToId (not rebuilt): 0x508400 (the holder record of an id, flag 1 attaches one) and
   0x507F10 (the holder setter, thiscall, one argument: the kind, ret 4; returns the info) */

namespace game::ai::entities {

/* 0x507FD0 (slot 0): frees the object when bit 0 is set; returns this */
CAIEntityInfoTower *CAIEntityInfoTower::ScalarDtor(uint32_t flags) {
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x507F50: kind 0 gets a new object (game_new(0x14), constructed in place); other kinds and a failed allocation give NULL */
CAIEntityInfoTower *CAIEntityInfoTower::Create(uint32_t infoKind) {
    if (infoKind != 0)
        return nullptr;
    void *memory = game_new(sizeof(CAIEntityInfoTower));
    if (memory == nullptr)
        return nullptr;
    return new (memory) CAIEntityInfoTower();
}

/* 0x508560: the holder record of the id is attached (flag 1); with a record, the setter gives it kind 0 and its info is the
   result. NULL when there is no record (the object is missing, or already has one). */
CAIEntityInfoTower *CAIEntityInfoTower::AttachToId(uint32_t id) {
    game::ai::taskforce::CAITaskForceMember *record = S4R_AIObjectTable_AttachRecord(id, 1);
    if (record == nullptr)
        return nullptr;
    return static_cast<game::ai::entities::CAIEntityInfoTower *>(record->SetInfo(0));
}

} /* namespace game::ai::entities */

/* 0x507F50 (cdecl) */
game::ai::entities::CAIEntityInfoTower *CC_CDECL S4R_CAIEntityInfoTower_Create(uint32_t infoKind) {
    return game::ai::entities::CAIEntityInfoTower::Create(infoKind);
}

/* 0x508560 (cdecl, one argument) */
game::ai::entities::CAIEntityInfoTower *CC_CDECL S4R_CAIEntityInfoTower_AttachToId(uint32_t id) {
    return game::ai::entities::CAIEntityInfoTower::AttachToId(id);
}

/* 0x507FD0 */
game::ai::entities::CAIEntityInfoTower *CC_THISCALL S4R_CAIEntityInfoTower_ScalarDtor(game::ai::entities::CAIEntityInfoTower *self, uint32_t flags) {
    game::ai::entities::CAIEntityInfoTower *result = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
