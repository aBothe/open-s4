/**
 * @file CAIEntityInfoTower.cpp
 * @brief CAIEntityInfoTower (namespace game::ai)
 * @details
 *   CAIEntityInfoTower (CAIEntityInfoTower.hpp), the tower's AI entity info (vtable 0x5F61F4, 0x14 bytes): the factory Create (0x507F50, cdecl; kind 0 gets a new object, other kinds NULL), the constructor (0x507FB0) and the scalar deleting destructor (0x507FD0, slot 0). The holder setter 0x507F10 (not rebuilt) is the only caller of Create. Checked: the build and checkrets only; not run in game.
 */

/* game/ai/CAIEntityInfoTower.cpp - CAIEntityInfoTower: the factory (0x507F50), the constructor (0x507FB0) and the scalar
   deleting destructor (0x507FD0) of the tower entity info */
#include "s4.h"
#include "game/ai/entities/CAIEntityInfoEx.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"

/* the original functions called by AttachToId (not rebuilt): 0x508400 (the holder record of an id, flag 1 attaches one) and
   0x507F10 (the holder setter, thiscall, one argument: the kind, ret 4; returns the info) */
#define FUN_00508400_AttachRecord ((void *(CC_CDECL *)(uint32_t id, uint32_t flag))0x00508400)
#define FUN_00507F10_SetInfo      ((game::ai::entities::CAIEntityInfoTower *(CC_THISCALL *)(void *holder, uint32_t kind))0x00507F10)

namespace game::ai::entities {

/* 0x507FB0: mov eax, ecx; clear kind (+4) and the dwords +8, +0xC, +0x10; mov [eax], 0x5F61F4; returns this */
CAIEntityInfoTower *CAIEntityInfoTower::Construct() {
    kind = 0;
    field08 = 0;
    field0C = 0;
    field10 = 0;
    vtable = VTBL_CAIEntityInfoTower;
    return this;
}

/* 0x507FD0 (slot 0): the base body first (the vtable goes back to CAIEntityInfoEx), then the free when bit 0 is set */
CAIEntityInfoTower *CAIEntityInfoTower::ScalarDtor(uint32_t flags) {
    static_cast<CAIEntityInfoEx *>(this)->DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x507F50: kind 0 gets a new object (game_new(0x14), then the constructor); other kinds and a failed allocation give NULL */
CAIEntityInfoTower *CAIEntityInfoTower::Create(uint32_t infoKind) {
    if (infoKind != 0)
        return nullptr;
    void *memory = game_new(0x14);
    if (memory == nullptr)
        return nullptr;
    return static_cast<CAIEntityInfoTower *>(memory)->Construct();
}

/* 0x508560: the holder record of the id is attached (flag 1); with a record, the setter gives it kind 0 and its info is the
   result. NULL when there is no record (the object is missing, or already has one). */
CAIEntityInfoTower *CAIEntityInfoTower::AttachToId(uint32_t id) {
    void *record = FUN_00508400_AttachRecord(id, 1);
    if (record == nullptr)
        return nullptr;
    return FUN_00507F10_SetInfo(record, 0);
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

/* 0x507FB0 */
game::ai::entities::CAIEntityInfoTower *CC_THISCALL S4R_CAIEntityInfoTower_Construct(game::ai::entities::CAIEntityInfoTower *self) {
    return self->Construct();
}

/* 0x507FD0 */
game::ai::entities::CAIEntityInfoTower *CC_THISCALL S4R_CAIEntityInfoTower_ScalarDtor(game::ai::entities::CAIEntityInfoTower *self, uint32_t flags) {
    return self->ScalarDtor(flags);
}
