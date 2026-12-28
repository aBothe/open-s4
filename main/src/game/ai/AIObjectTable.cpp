/**
 * @file AIObjectTable.cpp
 * @brief the AI's object table: the packed position of an object by id (namespace game::ai)
 * @details
 *   0x5082E0 (cdecl): CObjectList holds a pointer per id; the packed position is the dword at +0x18 of the object.
 *   ObjectDword4 (0x508230, cdecl): 0 when the id is not positive or the object is missing, else the dword at +4 of the object.
 *   ObjectWordC (0x5082C0, the word at +0xC) and ObjectListKindIs11 (0x508940, the list's byte at +0xC is 0x11) serve the Geologists tick (0x505810) and the Pioneers tick (0x5061A0).
 *   ObjectFlag24Or25 (0x5082F0) and ObjectFlag25 (0x508310): bits 24 and 25 of field14 (+0x14); false for no object. ObjectFlag24Or25AndSerial (0x508330) adds a serial check (+0x04 equals the argument); it is the test of CAIAgentAttack::CheckTarget.
 *   ObjectByte20HighNibble (0x5083A0), ObjectSetField14Bits (0x5083C0) and ObjectClearField14Bits (0x5083E0): no check of the object pointer, as the original.
 *   PostPlaceEvent (0x5085F0): the object, cast to IMovingEntity, gets a CEntityEvent (event 0x11, type 0xD) through its vtable slot 20. The meaning (placing a unit) is a guess from the callers.
 *   BuildingWord2AOrZero (0x5089A0): the word at +0x2A when the object is a building (kind 0x08), else 0.
 *   AttachRecord (0x508400): the holder record of an id. With flag bit 0, no field10 and the field14 bits 0x3000000 set, it allocates a zeroed 0x18-byte record and attaches it; otherwise it returns the current field10. This fixes the 0x51230D crash of the earlier port, which returned null when field10 was set.
 *   PostPlaceEvent casts with the RTTI descriptors 0x626AD8 and 0x626D00; the event vtable is 0x5C2524.
 *   ObjectKindNibble (0x5084C0, cdecl): field14 & 0xF of the object. ObjectKindNibbleFlagged (0x508360): the object exists, its kind nibble is the kind, and bit 24 or 25 of field14 is set.
 *   ObjectField14 (0x508390, cdecl): no null check, kept as an original bug (BUGS.md 143).
 */

/*
 * AIObjectTable.cpp - the packed position reader of the AI's object table (AIObjectTable.hpp). A leaf: it reads the table
 * and the object, with no call and no check (the original has none either).
 */
#include "game/tasks/EntityTaskNode.hpp"
#include "game/objects/MovingEntity.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/map/CellIndex.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

namespace game::ai {

/* 0x5082C0 (cdecl): the word at +0xC of the object */
uint32_t ObjectWordC(uint32_t id)
{
    return CObjectList::Instance()[id]->type;
}

/* 0x508940 (cdecl): the type of the task the entity is on (MovingEntity::task) is 0x11 */
uint32_t ObjectListKindIs11(uint32_t id)
{
    const auto *object = static_cast<const game::simulation::MovingEntity *>(CObjectList::Instance()[id]);
    return object->task->record.type == 0x11 ? 1 : 0;
}

/* 0x508230 (cdecl, one id): 0 when the id is not positive or the object is missing, else the dword at +4 of the object */
uint32_t ObjectDword4(int32_t id)
{
    if (id <= 0)
        return 0;
    const game::simulation::ObjectBase *object = CObjectList::Instance()[static_cast<uint32_t>(id)];
    if (!object)
        return 0;
    return static_cast<uint32_t>(object->serial);
}

/* 0x5082F0 (cdecl, one id, plain ret): the object exists and field14 has bit 24 or 25 set */
bool ObjectFlag24Or25(uint32_t id)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (!object)
        return false;
    return object->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
}

/* 0x508310 (cdecl, one id, plain ret): bit 25 of field14; no object gives false */
bool ObjectFlag25(uint32_t id)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (!object)
        return false;
    return object->HasFlag(ObjectFlags::Bit25);
}

/* 0x5083A0 (cdecl, one id): the high nibble of the byte at +0x20 */
uint32_t ObjectByte20HighNibble(uint32_t id)
{
    return CObjectList::Instance()[id]->Player();
}

/* 0x5083C0 (cdecl, two arguments): field14 |= bits */
void ObjectSetField14Bits(uint32_t id, uint32_t bits)
{
    CObjectList::Instance()[id]->AddFlag(static_cast<ObjectFlags>(bits));
}

/* 0x5083E0 (cdecl, two arguments): field14 &= ~bits */
void ObjectClearField14Bits(uint32_t id, uint32_t bits)
{
    CObjectList::Instance()[id]->RemoveFlag(static_cast<ObjectFlags>(bits));
}

/* 0x508330 (cdecl, two arguments): the object exists, field14 has bit 24 or 25, and the serial (+0x04) equals serial */
bool ObjectFlag24Or25AndSerial(uint32_t id, uint32_t serial)
{
    auto object = CObjectList::Instance()[id];
    if (object == nullptr)
        return false;
    return object->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25) && static_cast<uint32_t>(object->serial) == serial;
}

/* 0x5082E0 (cdecl) */
game::map::MapPosition ObjectPackedPosition(uint32_t id)
{
    return CObjectList::Instance()[id]->pos;
}

/* 0x508250 (cdecl, one id): the object's cell is the x (the low word of its position, unsigned) and the y (the high word, signed);
   the result is MapCellRecordLow of that cell. The wrap of y * stride is the same as the original's signed multiply. */
uint32_t ObjectCellRecordLow(uint32_t id)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return 0;
    const int raw = static_cast<int>(object->pos);
    const uint32_t x = static_cast<uint32_t>(raw) & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(raw >> 16);
    return game::ai::MapCellRecordLow(game::map::GridIndex(x, y));
}

/* 0x5084C0 (cdecl, one id): the kind nibble, the low 4 bits of field14 (+0x14) of the object */
uint32_t ObjectKindNibble(uint32_t id)
{
    return static_cast<uint32_t>(CObjectList::Instance()[id]->FlagClass());
}

/* 0x5084E0 (cdecl, four arguments): see the header */
void ObjectTypePosition(uint32_t id, uint32_t *type, int32_t *x, int32_t *y)
{
    auto object = CObjectList::Instance()[id];
    *type = static_cast<uint32_t>(object->FlagClass());
    const uint32_t packedPosition = static_cast<uint32_t>(static_cast<int>(object->pos));
    *x = static_cast<int32_t>(packedPosition & 0xFFFFu);
    *y = static_cast<int32_t>(packedPosition) >> 16;
}

/* 0x5089A0 (cdecl, one id): the word at +0x2A of a building (kind 0x08); 0 for no object or another kind */
uint32_t BuildingWord2AOrZero(uint32_t id)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (!object || object->kind != game::simulation::ObjectKind::Building)
        return 0;
    return static_cast<const game::simulation::CBuilding *>(object)->nextInList;
}

/* 0x5089C0 (cdecl, two arguments: the id and the sector, plain ret): a building (kind 8) with bit 25 of field14 set, whose cell's
   tile record (table A, the cell of point4C) has the sector word equal to the argument; false otherwise */
bool BuildingCellSectorIs(uint32_t id, uint32_t sector)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (!object || object->kind != game::simulation::ObjectKind::Building)
        return false;
    if (!ObjectFlag25(id))
        return false;
    const game::simulation::CBuilding *building = static_cast<const game::simulation::CBuilding *>(object);
    const game::map::CellIndex cell = game::map::PositionIndex(game::map::MapPosition(building->point4C));
    return MapCellRecordLow(cell) == sector;
}

/* 0x508360 (cdecl, two arguments, plain ret): the object exists, its kind nibble is the kind, and field14 has bit 24 or 25 */
bool ObjectKindNibbleFlagged(uint32_t id, uint32_t kind)
{
    const game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (!object)
        return false;
    return static_cast<uint32_t>(object->FlagClass()) == kind && object->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
}

/* 0x508390 (cdecl, one id, plain ret): field14 of the object */
ObjectFlags ObjectField14(uint32_t id)
{
    /* bug of the original kept: no check of the object pointer; an empty id reads field14 from address 0x14 (see BUGS.md) */
    return CObjectList::Instance()[id]->flags;
}

/* the original's __RTDynamicCast import and the type descriptors of 0x5085F0: the object table entry, cast from IEntity
   to IMovingEntity */
#define PLACE_RTDYNAMICCAST msvc6::RTDynamicCast
/* the vtable slot that takes a CEntityEvent (IMovingEntity, the slot 0x50 of the original) */
#define PLACE_ENTITY_EVENT_SLOT 20

/* 0x5085F0 (cdecl, four arguments: the id, x, y, flag): the object of the id, cast to IMovingEntity (nothing when the cast
   fails), gets a CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD, data0 4 when the flag's low byte is 0 else 0, data1
   (y << 16) + x, data2 0} through its vtable slot 20. The original's FS-based SEH frame is not reproduced: the body has no
   destructor call. */
void PostPlaceEvent(uint32_t id, uint32_t x, uint32_t y, uint32_t flag)
{
    void *entity = PLACE_RTDYNAMICCAST(CObjectList::Instance()[id], 0, game::RttiTypes::IEntity(), game::RttiTypes::IMovingEntity(), 0);
    if (entity == nullptr) {
        return;
    }
    game::tasks::CEntityEvent ev;
    ev.vtbl = ENTITY_EVENT_VTBL;
    ev.event = 0x11;
    ev.type = 0xD;
    ev.data0 = (flag & 0xFFu) != 0 ? 0 : 4;
    ev.data1 = static_cast<int>((y << 16) + x);
    ev.data2 = 0;
    reinterpret_cast<void(CC_THISCALL *)(void *, game::tasks::CEntityEvent *)>(VFUNC(entity, PLACE_ENTITY_EVENT_SLOT))(entity, &ev);
}

/* 0x5088A0 (cdecl, one id argument; ret 0): the object of the id, when it is a vehicle (kind 0x02 or 0x04, the byte +0xA), gets a
   CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD, data0 0x12, data1 0, data2 0} through its primary vtable slot 20. The object
   is called as it is (no cast, as the original's `call [eax+0x50]` with ecx = the object). The original's SEH frame has no catch and
   no destructor call, so it is not reproduced. */
void FlaggedObjectStep(uint32_t id)
{
    game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return;
    if (object->kind != game::simulation::ObjectKind::Vehicle && object->kind != game::simulation::ObjectKind::VehicleAlt)
        return;
    game::tasks::CEntityEvent ev;
    ev.vtbl = ENTITY_EVENT_VTBL;
    ev.event = 0x11;
    ev.type = 0xD;
    ev.data0 = 0x12;
    ev.data1 = 0;
    ev.data2 = 0;
    object->CallPostEvent(&ev); /* slot 20 (PostEvent in the vehicles, NoOp4c in ObjectBase): the same call as before */
}

/* the original's operator new import (0x5B0242, cdecl, one size argument) */

/* 0x508400 (cdecl, the id and the flag, ret 0): when the flag's bit 0 is set, the object has no aiMember yet and its field14
   has bit 24 or 25, a new 0x18-byte record is made (the word id at +0, the rest zero), ReplaceAiMember makes it aiMember, and it is
   returned. Otherwise the object's aiMember is returned (null for no object). The original loads aiMember before its tests, so
   the flag-0 callers (the CAITaskForce removal, the tower and dark-tribe lookups) get the existing record. The original's SEH
   frame is not reproduced: C++ EH is off in this build. */
taskforce::CAITaskForceMember *AttachRecord(uint32_t id, uint32_t flag)
{
    game::simulation::ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    if ((flag & 1u) != 0 && object->aiMember == nullptr && object->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
        auto *record = static_cast<taskforce::CAITaskForceMember *>(game_new(sizeof(taskforce::CAITaskForceMember)));
        if (record != nullptr) {
            for (uint32_t i = 0; i < sizeof(*record); ++i)
                reinterpret_cast<uint8_t *>(record)[i] = 0;
            record->id = static_cast<uint16_t>(id);
        }
        /* the original calls ReplaceAiMember even when no record was allocated */
        object->ReplaceAiMember(record);
        return record;
    }
    return object->aiMember;
}

} /* namespace game::ai */

uint32_t CC_CDECL S4R_AIObjectTable_KindNibble(uint32_t id)
{
    return game::ai::ObjectKindNibble(id);
}

void CC_CDECL S4R_AIObjectTable_TypePosition(uint32_t id, uint32_t *type, int32_t *x, int32_t *y)
{
    game::ai::ObjectTypePosition(id, type, x, y);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_CDECL S4R_AIObjectTable_BuildingWord2A(uint32_t id)
{
    return game::ai::BuildingWord2AOrZero(id);
}

bool CC_CDECL S4R_AIObjectTable_BuildingCellSectorIs(uint32_t id, uint32_t sector)
{
    const bool result = game::ai::BuildingCellSectorIs(id, sector);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_CDECL S4R_AIObjectTable_KindNibbleFlagged(uint32_t id, uint32_t kind)
{
    return game::ai::ObjectKindNibbleFlagged(id, kind);
}

uint32_t CC_CDECL S4R_AIObjectTable_Field14(uint32_t id)
{
    return game::simulation::Bits(CObjectList::Instance()[id]->flags);
}

uint32_t CC_CDECL S4R_AIObjectTable_WordC(uint32_t id)
{
    return game::ai::ObjectWordC(id);
}

uint32_t CC_CDECL S4R_AIObjectTable_ListKindIs11(uint32_t id)
{
    return game::ai::ObjectListKindIs11(id);
}

bool CC_CDECL S4R_AIObjectTable_Flag24Or25(uint32_t id)
{
    return game::ai::ObjectFlag24Or25(id);
}

bool CC_CDECL S4R_AIObjectTable_Flag25(uint32_t id)
{
    return game::ai::ObjectFlag25(id);
}

uint32_t CC_CDECL S4R_AIObjectTable_ByteNibble20(uint32_t id)
{
    return game::ai::ObjectByte20HighNibble(id);
}

void CC_CDECL S4R_AIObjectTable_SetField14Bits(uint32_t id, uint32_t bits)
{
    game::ai::ObjectSetField14Bits(id, bits);
}

void CC_CDECL S4R_AIObjectTable_ClearField14Bits(uint32_t id, uint32_t bits)
{
    game::ai::ObjectClearField14Bits(id, bits);
}

bool CC_CDECL S4R_AIObjectTable_Flag24Or25AndSerial(uint32_t id, uint32_t serial)
{
    return game::ai::ObjectFlag24Or25AndSerial(id, serial);
}

uint32_t CC_CDECL S4R_AIObjectTable_PackedPosition(uint32_t id)
{
    return static_cast<uint32_t>(static_cast<int>(game::ai::ObjectPackedPosition(id)));
}

uint32_t CC_CDECL S4R_AIObjectTable_Dword4(int32_t id)
{
    return game::ai::ObjectDword4(id);
}

/* 0x5085F0 (cdecl, four arguments, plain ret) */
void CC_CDECL S4R_AIObjectTable_PostPlaceEvent(uint32_t id, uint32_t x, uint32_t y, uint32_t flag)
{
    game::ai::PostPlaceEvent(id, x, y, flag);
}

/* 0x5088A0 (cdecl, one id argument; ret 0) */
void CC_CDECL S4R_AIObjectTable_FlaggedObjectStep(uint32_t id)
{
    game::ai::FlaggedObjectStep(id);
}

/* 0x508400 (cdecl, two arguments, returns the record or the aiMember lookup; see game::ai::AttachRecord) */
game::ai::taskforce::CAITaskForceMember *CC_CDECL S4R_AIObjectTable_AttachRecord(uint32_t id, uint32_t flag)
{
    return game::ai::AttachRecord(id, flag);
}

/* 0x508AB0 (cdecl, one argument, plain ret): the dword at +0x4C of object id when its type byte (+0xA) is 8, else -1 (also -1
 * for an empty id). Read straight from CObjectList. */
uint32_t CC_CDECL S4R_AIObjectTable_Dword4C_508AB0(uint32_t id)
{
    const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Building)
        return 0xFFFFFFFFu;
    return static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point4C);
}

/* 0x508250 (cdecl, one argument: the id; plain ret): thunk to ObjectCellRecordLow */
uint32_t CC_CDECL S4R_AIObjectTable_CellRecordLow_508250(uint32_t id)
{
    const uint32_t result = game::ai::ObjectCellRecordLow(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

