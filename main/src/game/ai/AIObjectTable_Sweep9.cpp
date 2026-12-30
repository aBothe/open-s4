/**
 * @file AIObjectTable_Sweep9.cpp
 * @brief Four lookups of the sweep K=9 in the object table (0x738A4C) and the sector table (0x7798A4); see AIObjectTable_Sweep9.hpp.
 */
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/ai/AIObjectTable_Sweep9.hpp"
#include "game/objects/CBuilding.hpp"

namespace game::ai {

namespace {
const uintptr_t kSectorTableAddress = reinterpret_cast<uintptr_t>(game::ecosector::CEcoSectorManager::Instance().slots);  /* dword pointers to the sector entries, indexed by id */
constexpr uint32_t kSectorTableIdLimit = 0x4000u;
constexpr uint32_t kBuildingKind = 8u;

/* the object (or sector entry) of an id, read from a pointer table at the address; null for a null entry */
game::simulation::ObjectBase *TableEntry(uintptr_t tableAddress, uint32_t id)
{
    return reinterpret_cast<game::simulation::ObjectBase *const *>(tableAddress)[id];
}
} /* namespace */

/* 0x508490 (cdecl; plain ret): the entry is read without a check, as the original does. */
void ReadObjectFieldsAt0A0C18(uint32_t id, uint32_t *byteField, uint32_t *wordField, uint32_t *dwordField)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    *byteField = static_cast<uint8_t>(object->kind);
    *wordField = object->type;
    *dwordField = *reinterpret_cast<const uint32_t *>(&object->pos);
}

/* 0x508A80 (cdecl; plain ret): the building test is the byte at +0x0A equal to 8. */
int32_t BuildingFlag1DOrMinusOne(uint32_t id)
{
    game::simulation::ObjectBase *const object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != kBuildingKind)
        return -1;
    return static_cast<game::simulation::CBuilding *>(object)->role->hasTarget != 0 ? 1 : 0;
}

/* 0x509760 (cdecl; plain ret): the id is compared unsigned with 0x4000 (jae). */
uint32_t SectorTableEntryPresent(uint32_t id)
{
    if (id >= kSectorTableIdLimit)
        return 0;
    return TableEntry(kSectorTableAddress, id) != nullptr ? 1u : 0u;
}

/* 0x509A00 (thiscall, one stack argument; ret 4): the id is compared signed (jle). The word at +0x2A of the object is read through
 * the integer address, so that a missing object faults on address 0x2A as the original does. */
bool ReplaceIdWithBuildingWord2A(int32_t *idPointer, uint32_t *result)
{
    const int32_t id = *idPointer;
    if (id <= 0)
        return false;
    game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(id)];
    if (object == nullptr || static_cast<uint8_t>(object->kind) != kBuildingKind)
        object = nullptr;
    const uint32_t word = *reinterpret_cast<const uint16_t *>(reinterpret_cast<uintptr_t>(object) + 0x2A);
    *idPointer = static_cast<int32_t>(word);
    *result = static_cast<uint32_t>(S4R_CBuilding_CellOfPoint4C(reinterpret_cast<game::simulation::CBuilding *>(object)));
    return true;
}

} /* namespace game::ai */

/* 0x508490: thunk to game::ai::ReadObjectFieldsAt0A0C18 (cdecl; plain ret) */
void CC_CDECL S4R_AIObjectTable_ReadFieldsAt0A0C18_508490(uint32_t id, uint32_t *byteField, uint32_t *wordField, uint32_t *dwordField)
{
    game::ai::ReadObjectFieldsAt0A0C18(id, byteField, wordField, dwordField);
    S4R_NO_TAIL_JUMP();
}

/* 0x508A80: thunk to game::ai::BuildingFlag1DOrMinusOne (cdecl; plain ret) */
int32_t CC_CDECL S4R_AIObjectTable_BuildingFlag1DOrMinusOne_508A80(uint32_t id)
{
    const int32_t result = game::ai::BuildingFlag1DOrMinusOne(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x509760: thunk to game::ai::SectorTableEntryPresent (cdecl; plain ret) */
uint32_t CC_CDECL S4R_AIObjectTable_SectorTableEntryPresent_509760(uint32_t id)
{
    const uint32_t result = game::ai::SectorTableEntryPresent(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x509A00: thunk to game::ai::ReplaceIdWithBuildingWord2A (thiscall, one stack argument; ret 4; returns al) */
bool CC_THISCALL S4R_AIObjectTable_ReplaceIdWithBuildingWord2A_509A00(int32_t *idPointer, uint32_t *result)
{
    const bool found = game::ai::ReplaceIdWithBuildingWord2A(idPointer, result);
    S4R_NO_TAIL_JUMP();
    return found;
}
