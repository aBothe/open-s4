/**
 * @file CCart.cpp
 * @brief CCart
 * @details
 *   `src/game/CCart.cpp` (with `CCart.hpp`)
 *   CCart::TakeDamage (0x461220, virtual slot 8 of 0x5C9B78). The byte at +0xD4 set: ObjectBase::SubHealth (0x4728D0, rebuilt).
 *   Clear: the predicate 0x461870, then 0x460AF0 and 0x461930 (both still original, the boundary), and the flags at +0x14 lose
 *   the bits 0x30000 (`& 0xFFFCFFFF`). The three original calls are the nested helpers of this function, not rebuilt yet.
 *   CCart::ReleaseGarrison (0x462140, thiscall, ret 0; a guess for the name, the callers are 0x460B49 in 0x460AF1 and 0x461603 in
 *   the wrapper 0x461600): for each garrison slot (the list is read again at every step) the entity of the slot's id (the object
 *   table 0x738A4C) gets tasks through its vtable slot 20 (0x50): a flagged slot two tasks (types 0x19 and 0x11 / sub 0xD) one hex
 *   step from the cart (the step table 0x66E70C, index (heading + 3) % 6); an unflagged slot one task of type 9 with the cart's
 *   id, and when the entity's word0C is 1 it is pushed to its eco sector (slot 1, the sector table 0x7798A4) or, when the cell's
 *   sector is 0, its id is released (CObjectManager::ReleaseId 0x455550). The slot list is emptied at the end (the copy 0x4632A0
 *   of an empty range, then last = first).
 *   CCart::DepositGarrisonPlans (0x4625E0, thiscall, ret 0, returns true): each plan with word2 and a count places its goods
 *   around the cart (CPileManager::DepositNear, 0x41B6F0, rebuilt; chunks of up to eight), the count is zeroed, the plan list is
 *   emptied and the flag bits 0xFFFCFFFF of field14 are kept (the same mask as TakeDamage).
 *   Checked: the disassembly and the stack check only. The garrison slots are filled by the original (0x462D50, the cart
 *   constructor's caller), so the path is not run by the test missions yet. Not reproduced: the EH frame (handler 0x5B3D88); its
 *   cleanups only store the task vtable (no destructor work), so the rebuilt function has no frame. A null entity (object id 0)
 *   is dereferenced as the original does.
 */
#include "s4.h"
#include "game/CCart.hpp"
#include "game/EntityConstants.hpp"
#include "game/EntityTask.hpp"
#include "game/ObjectIds.hpp"
#include "game/CObjectManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/CPileManager.hpp"
#include "game/MapPosition.hpp"

namespace game::simulation {

/* the nested original helpers (thiscall, no arguments) of the cart's damage path; not rebuilt yet */
#define FUN_00461870_CartPredicate ((uint8_t(CC_THISCALL *)(void *))0x00461870)  /* the predicate: true for the release path */
#define FUN_00460AF0_CartRelease   ((void(CC_THISCALL *)(void *))0x00460AF0)     /* the release when the predicate is true */
#define FUN_00461930_CartNotify    ((void(CC_THISCALL *)(void *))0x00461930)     /* the notify after the release */

/* the flag bits of the cleared pair at the cart's +0x14 (field14) */
#define CART_FLAG_CLEAR_MASK 0xFFFCFFFFu

/* the cell's record index (the eco sector's slot index table, 0x681DFC, one word per cell) and the sector records (20 bytes each,
   0x9040FC: the high word of the first dword is the sector index) and the sector table (0x7798A4) */
#define CELL_SLOT_INDEX     GAME_VAR(uint16_t *, 0x00681DFC)
#define SECTOR_RECORDS      0x009040FC
#define ECO_SECTOR_TABLE    GAME_VAR(game::ecosector::CEcoSector **, 0x007798A4)

/* 0x461220 (thiscall, one argument: the amount; ret 4). Virtual slot 8. */
void CCart::TakeDamage(int amount)
{
    if (reinterpret_cast<uint8_t *>(this)[kDirectDamageByte]) {
        ObjectBase::SubHealth(amount);
        return;
    }
    if (FUN_00461870_CartPredicate(this)) {
        FUN_00460AF0_CartRelease(this);
        field14 = static_cast<int>(static_cast<uint32_t>(field14) & CART_FLAG_CLEAR_MASK);
        FUN_00461930_CartNotify(this);
    } else {
        field14 = static_cast<int>(static_cast<uint32_t>(field14) & CART_FLAG_CLEAR_MASK);
    }
}

/* the task of an entity: its vtable slot 20 (0x50) takes the task record by pointer (thiscall, one argument) */
static void PostTask(ObjectBase *entity, EntityTask *task)
{
    ((void(CC_THISCALL *)(void *, void *))VFUNC(entity, 20))(entity, task);
}

/* the position one hex step from pos (as UnloadPassengers, IFlyingEntity.cpp): the low word gets dx, the high word gets dy, and the
   low word is not wrapped. The step is (heading + 3) % 6 with a signed heading (idiv truncates). */
static int HexStepPosition(int pos, uint8_t heading)
{
    const int index = ((int)(int8_t)heading + 3) % 6;
    const int8_t *step = HEX_STEP_TABLE + index * 4;
    const int dx = step[0];
    const int dy = step[1];
    const game::MapPosition at(pos);
    const int lo = at.FineX();
    const int hi = at.FineY();
    uint32_t value = (uint32_t)(hi + dy) << 16;
    value += (uint32_t)(lo + dx);
    return (int)value;
}

/* the entity's cell of the cart: its sector (the high word of the record of the cell) gets the entity at the front of slot 1; a cell
   without a sector releases the entity's id. The cell is the cart's cell (CellIndex, 0x472930). */
static void PushOrReleaseEntity(CCart *cart, ObjectBase *entity)
{
    const unsigned cell = cart->CellIndex();
    const uint32_t record = *reinterpret_cast<const uint32_t *>(SECTOR_RECORDS + 20 * (unsigned)CELL_SLOT_INDEX[cell]);
    const unsigned sector = record >> 16;
    if (sector == 0) {
        CObjectManager::ReleaseId(entity->id); /* 0x455550 */
        return;
    }
    game::ecosector::CEcoSector *ecoSector = ECO_SECTOR_TABLE[sector];
    if (ecoSector != nullptr)
        ecoSector->Push(1, entity->id); /* 0x49A730 */
}

/* 0x4625E0 (thiscall, no arguments; ret 0; returns true): see CCart.hpp. The position is taken as the original does: the low word
   is x and the high word (arithmetic shift) is y. The plan record: word0 the count, word1 the goods kind, word2 the flag. */
bool CCart::DepositGarrisonPlans()
{
    for (unsigned index = 0;; index++) {
        if (garrisonPlans.first == nullptr || index >= garrisonPlans.Size())
            break;
        game::garrison::CGarrisonPlan &plan = garrisonPlans.first[index];
        if (plan.word2 != 0 && plan.word0 != 0) {
            /* the count is read again at every pass; a callee may change the plan */
            for (int done = 0; done < (int32_t)plan.word0;) {
                int chunk = (int32_t)plan.word0 - done;
                if (chunk > 8)
                    chunk = 8;
                const game::MapPosition at(pos);
                const int x = at.FineX();
                const int y = at.FineY();
                game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)plan.word1, chunk); /* 0x41B6F0 */
                done += chunk;
            }
            plan.word0 = 0; /* the count is used up (also when it was not positive, as the original stores it in both cases) */
        }
    }
    /* the list is emptied: the copy of an empty range, then last = first */
    garrisonPlans.last = garrisonPlans.first;
    field14 = static_cast<int>(static_cast<uint32_t>(field14) & CART_FLAG_CLEAR_MASK);
    return true;
}

/* 0x462140 (thiscall, no arguments; ret 0): see the @details above. */
void CCart::ReleaseGarrison()
{
    for (unsigned index = 0;; index++) {
        /* the list is read again at every step: the tasks of a callee may change it */
        if (garrisonSlots.first == nullptr || index >= garrisonSlots.Size())
            break;
        const game::garrison::CGarrisonSlot &slot = garrisonSlots.first[index];
        ObjectBase *entity = g_objects[slot.word8];

        if (slot.flag4 != 0) {
            /* two tasks one hex step from the cart: a leave (type 0x19) and a carry (type 0x11, sub-type 0xD) */
            const int target = HexStepPosition(pos, heading);
            EntityTask leave = {ENTITY_EVENT_VTBL, 0x19, 0, 0, target, 0};
            EntityTask carry = {ENTITY_EVENT_VTBL, 0x11, 0xD, 0, target, 0};
            PostTask(entity, &leave);
            PostTask(entity, &carry);
        } else {
            /* one task of type 9 with the cart's id (the word at +8) */
            EntityTask release = {ENTITY_EVENT_VTBL, 9, 0, id, 0, 0};
            PostTask(entity, &release);
            if (entity->word0C == 1)
                PushOrReleaseEntity(this, entity);
        }
    }
    /* the copy of the empty range (from last to last) and last = first: the list is empty */
    garrisonSlots.last = garrisonSlots.first;
}

}

CC_THISCALL void S4R_CCart_TakeDamage(game::simulation::CCart *self, int amount)
{
    self->TakeDamage(amount);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCart_ReleaseGarrison(game::simulation::CCart *self)
{
    self->ReleaseGarrison();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CCart_DepositGarrisonPlans(game::simulation::CCart *self)
{
    const bool result = self->DepositGarrisonPlans();
    S4R_NO_TAIL_JUMP();
    return result;
}
