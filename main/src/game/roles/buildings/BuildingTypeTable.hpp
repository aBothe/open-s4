/* game/roles/buildings/BuildingTypeTable.hpp - the building-type table of S4_Main.exe (0x68CFB0): one entry of 0x350 bytes
   (848 bytes) per index. The building roles that read a building's type use it. The index of a building's entry is
   83 * (the low nibble of byte +0x20) + the word at +0x0C (BuildingTypeEntryOf); the big, lookout and small temple roles
   index it by a row number y instead (BuildingTypeEntry(y)). The footprint records of the barrack and the storage and
   trading roles start at the same address; they keep their own names. */
#ifndef S4R_ROLES_BUILDINGS_BUILDINGTYPETABLE_HPP
#define S4R_ROLES_BUILDINGS_BUILDINGTYPETABLE_HPP

#include "game/buildings/BuildingFootprint.hpp"
#include "game/buildings/BuildingInfoMemory.hpp"
#include <stdint.h>
#include "game/objects/ObjectBase.hpp"

namespace game {
namespace roles {
namespace buildings {

/* the table at 0x68CFB0, its entry size and the factor of the kind nibble in the index */
inline uintptr_t BuildingTypeTableAddress() { return ::game::buildings::BuildingInfoAddress(); }
constexpr unsigned  kBuildingTypeEntrySize = 0x350;
constexpr unsigned  kBuildingTypeKindStep  = 83;

/* the entry at an index: 0x68CFB0 + index * 0x350 */
inline uint8_t *BuildingTypeEntry(unsigned index)
{
    return reinterpret_cast<uint8_t *>(BuildingTypeTableAddress() + index * kBuildingTypeEntrySize);
}

/* the entry of an object's type: the index is 83 * (byte +0x20 & 0xF) + the word at +0x0C */
inline ::game::buildings::BuildingFootprint *BuildingTypeEntryOf(game::simulation::ObjectBase *obj)
{
    uint32_t kind = static_cast<unsigned>(obj->Race());
    return &::game::buildings::BuildingFootprint::At(kind * kBuildingTypeKindStep + obj->type);
}

}
}
}

#endif
