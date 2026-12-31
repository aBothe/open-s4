/* game/objects/CCart_ConstructCreated.cpp - the cart constructor for a new object, the original 0x45F860 (the cart's constructor for a new object).
   (thiscall, seven stack arguments: the id, y to vehicleId, the creation id, heading, allocatorByte; ret 0x1C; returns this.)
   The original calls the wheeled base constructor 0x46DEA0 (CWheeler::ConstructCreated) with the same arguments, except that the
   fifth is the base kind: 5 for the creation id 0x406, else the creation id. Then the garrison lists are made empty with the
   allocator byte allocatorByte, the cart's own fields are cleared, sectorMatchD5 is set from the cell's sector
   (the same test as CCart::Step), the goods slots' kind and count are zeroed (their spare dword is not written), the state byte
   (+0x67) is copied to lastTask, the bits 0x30000 are cleared, UpdateStateFlags runs, and for the creation id 0x406 the starting
   garrison is filled (0x462D50). The unwind of the original is not reproduced: the base and the lists have no action of their own
   here, as in ConstructForLoad. */
#include "game/objects/VehicleKind.hpp"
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
constexpr uint32_t kStartingGarrisonBaseKind = static_cast<uint32_t>(VehicleKind::Cart);

}

/* 0x45F860 (thiscall, seven stack arguments; ret 0x1C; returns this): see the file header. */
CCart::CCart(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
    : CWheeler(x, y, player, id, (type == kStartingGarrisonId) ? kStartingGarrisonBaseKind : type, heading, finished)
{
    /* the two garrison lists: the allocator byte is allocatorByte's low byte, the first, last and end pointers are zero */
    const uint8_t allocByte = static_cast<uint8_t>(finished);
    garrisonSlots.Construct(&allocByte);
    garrisonPlans.Construct(&allocByte);

    pioneersInside = 0;
    carriersInside = 0;
    pioneersWanted = 0;
    carriersWanted = 0;
    isFoundationCart = 0;
    arrivedGoodsTotal = 0;
    requiredGoodsTotal = 0;
    valueDC = 0;
    flag129 = 0;
    field12C = -1;
    flag13D = 0;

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

    lastTask = currentTask;
    flags &= ~(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    objectIdA = 0;
    objectIdB = 0;
    pending138 = 0;
    flag128 = 0;
    flag12A = 0;

    UpdateStateFlags();
    if (type == kStartingGarrisonId)
        FillStartingGarrison();
}

}

/* 0x45F860 (thiscall, seven stack arguments; ret 0x1C; returns this): the hook thunk of the constructor for a new cart */
game::simulation::CCart *CC_THISCALL S4R_CCart_ConstructCreated(game::simulation::CCart *self, int32_t x, uint32_t y, uint32_t player,
                                                              uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    game::simulation::CCart *const result = new (self) game::simulation::CCart(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();
    return result;
}
