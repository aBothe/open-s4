/* game/objects/CCart_ConstructCreated.cpp - CCart::ConstructCreated, the original 0x45F860 (the cart's constructor for a new object).
   (thiscall, seven stack arguments: the id, y to vehicleId, the creation id, heading, allocatorByte; ret 0x1C; returns this.)
   The original calls the wheeled base constructor 0x46DEA0 (CWheeler::ConstructCreated) with the same arguments, except that the
   fifth is the base kind: 5 for the creation id 0x406, else the creation id. Then the garrison lists are made empty with the
   allocator byte allocatorByte, the cart's own fields are cleared, the vtable 0x5C9B78 is stored, sectorMatchD5 is set from the cell's sector
   (the same test as CCart::Step), the goods slots' kind and count are zeroed (their spare dword is not written), the state byte
   (+0x67) is copied to lastKind, the bits 0x30000 are cleared, UpdateStateFlags runs, and for the creation id 0x406 the starting
   garrison is filled (0x462D50). The unwind of the original is not reproduced: the base and the lists have no action of their own
   here, as in ConstructForLoad. */
#include "s4.h"
#include "msvc6.h"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CWheeler.hpp"
#include "game/objects/CartGoodsSlot.hpp"
#include "game/objects/ObjectFlags.hpp"

namespace game::simulation {

namespace {

/* the creation id that gets the starting garrison; its base kind is 5 (the original's `mov eax, 5` when the id is 0x406) */
constexpr uint32_t kStartingGarrisonId = 0x406;
constexpr uint32_t kStartingGarrisonBaseKind = 5;

}

/* 0x45F860 (thiscall, seven stack arguments; ret 0x1C; returns this): see the file header. */
CCart *CCart::ConstructCreated(int32_t id, uint32_t y, uint32_t player, uint32_t vehicleId, uint32_t creationId, uint32_t heading, uint32_t allocatorByte)
{
    const uint32_t baseKind = (creationId == kStartingGarrisonId) ? kStartingGarrisonBaseKind : creationId;
    /* the original runs the wheeled base constructor on the cart; CCart does not derive from CWheeler here */
    reinterpret_cast<CWheeler *>(this)->ConstructCreated(id, y, player, vehicleId, baseKind, heading, allocatorByte);

    /* the two garrison lists: the allocator byte is allocatorByte's low byte, the first, last and end pointers are zero */
    const uint8_t allocByte = static_cast<uint8_t>(allocatorByte);
    garrisonSlots.Construct(&allocByte);
    garrisonPlans.Construct(&allocByte);

    counterD0 = 0;
    counterD1 = 0;
    counterD2 = 0;
    counterD3 = 0;
    directDamageD4 = 0;
    planByteD6 = 0;
    limitD7 = 0;
    valueDC = 0;
    flag129 = 0;
    field12C = -1;
    flag13D = 0;

    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C9B78);

    if (allocByte == 0)
        AddFlag(ObjectFlags::Bit25 | ObjectFlags::Visible);

    /* the sector test of the cell, as CCart::Step makes it: the tile's eco sector owned by the cart's player */
    uint8_t match = 0;
    const uint16_t tile = game::map::Landscape::Get().TileIds()[CellIndex()];
    const uint16_t sector = game::map::TileRecord::At(tile).EcoSector();
    if (sector != 0) {
        const game::ecosector::CEcoSector *record = game::ecosector::CEcoSectorManager::Instance().slots[sector];
        if (record->owner == Player())
            match = 1;
    }
    sectorMatchD5 = match;

    for (CartGoodsSlot &slot : goods) {
        slot.kind = 0;
        slot.count = 0;
    }

    lastKind = kindByte;
    flags &= ~(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    objectIdA = 0;
    objectIdB = 0;
    pending138 = 0;
    flag128 = 0;
    flag12A = 0;

    UpdateStateFlags();
    if (creationId == kStartingGarrisonId)
        FillStartingGarrison();
    return this;
}

}

/* 0x45F860 (thiscall, seven stack arguments; ret 0x1C; returns this): the hook thunk of CCart::ConstructCreated */
game::simulation::CCart *CC_THISCALL S4R_CCart_ConstructCreated(game::simulation::CCart *self, int32_t id, uint32_t y, uint32_t player,
                                                              uint32_t vehicleId, uint32_t creationId, uint32_t heading, uint32_t allocatorByte)
{
    game::simulation::CCart *const result = self->ConstructCreated(id, y, player, vehicleId, creationId, heading, allocatorByte);
    S4R_NO_TAIL_JUMP();
    return result;
}
