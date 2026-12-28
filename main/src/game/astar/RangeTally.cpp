/**
 * @file RangeTally.cpp
 * @brief RangeTally (RangeTally.hpp): the object tally of a range, at 0x51D530.
 */
#include "game/ai/AIMaskTables.hpp"
#include "game/map/HexDistance.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/astar/RangeTally.hpp"
#include "game/map/BlockList.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/CellObjectRecord.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;

namespace game::astar {

namespace {

/* the object of an id (CObjectList) */
const game::simulation::ObjectBase *ObjectOfId(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

/* the sector of a tile record (the low word of the dword at +0 of the record at 0x9040FC, 20 bytes each) */
uint32_t SectorOfRecord(uint32_t rec)
{
    return game::map::TileRecord::At(rec).Sector();
}

/* frame slots of the original, by its address offset from the frame base (after the pushes; the loop body pushes one more dword,
   so the body reads the same slots four bytes higher). Index = offset / 4. */
constexpr uint32_t kSlotCount0 = 0x14 / 4;  /* cnt[0] at 0x14, cnt[1] at 0x18, cnt[2] at 0x1C, cnt[3] at 0x20 */
constexpr uint32_t kSlotSum0 = 0x20 / 4;    /* sum[0] at 0x20, sum[1] at 0x24, sum[2] at 0x28, sum[3] at 0x2C (shares the team mask) */
constexpr uint32_t kSlotMask = 0x2C / 4;    /* the team mask of the player, read on each object */

} /* namespace */

/* 0x51D530 (cdecl, five arguments; ret 0): Count. The frame slots of the original are kept in one array, so the sharing of the
   count and sum slots is reproduced: cnt[3] is the sum[0] slot, and sum[3] is the team mask slot. */
void RangeTally::Count(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cellRec = game::map::Landscape::Get().TileIds();
    const uint16_t *tileA = game::map::Landscape::Get().TerritoryIndex();
    const uint32_t key = SectorOfRecord(cellRec[width * y + x]);

    game::map::BlockList cells;
    cells.Collect(x, y, radius);

    uint32_t slot[0x30 / 4] = {};
    slot[kSlotMask] = game::ai::AIMaskTables::PlayerMasks()[player];

    const int32_t count = static_cast<int32_t>(cells.count);
    for (int32_t i = 0; i < count; ++i) {
        const int32_t cx = cells.cells[i].x;
        const int32_t cy = cells.cells[i].y;
        const uint32_t block = static_cast<uint32_t>((cy << 6) + cx);
        uint32_t id = game::movement::WalkTables::CellLists()[5 * block].head;
        while (id != 0) {
            const game::simulation::ObjectBase *o = ObjectOfId(id);
            const uint32_t type = static_cast<uint32_t>(o->FlagClass());
            if (((1u << type) & 0x3Cu) != 0) {
                const uint32_t pos = static_cast<uint32_t>(static_cast<int>(o->pos));
                const int32_t row = static_cast<int32_t>(pos) >> 16;
                const int32_t col = static_cast<int32_t>(pos & 0xFFFFu);
                if (SectorOfRecord(tileA[width * row + col]) == key) {
                    const int32_t dist = game::map::HexDistance(col - x, row - y);
                    if (dist <= radius) {
                        const uint32_t g = o->Player();
                        const int32_t bit = static_cast<int32_t>(1u << (g & 31u)) >> 1;
                        const uint32_t notAlly = (static_cast<uint32_t>(bit) & slot[kSlotMask]) != 0 ? 0u : 1u;
                        const uint32_t own = g == static_cast<uint32_t>(player) ? 1u : 0u;
                        const uint32_t idx = own + 2u * notAlly;
                        slot[kSlotCount0 + idx] += 1;
                        const uint32_t kind = o->type;
                        int32_t w = static_cast<int32_t>(static_cast<uint32_t>(game::movement::WalkTables::TypeValueB()[kind]) << 4);
                        if (dist > 12)
                            w /= dist;
                        slot[kSlotSum0 + idx] += static_cast<uint32_t>(w);
                    }
                }
            }
            id = o->hdr.nextId;
        }
    }

    out[0] = slot[kSlotCount0 + 1];
    out[1] = slot[kSlotCount0 + 0];
    out[2] = slot[kSlotCount0 + 1];
    out[3] = slot[kSlotSum0 + 0];
    out[4] = slot[kSlotCount0 + 2];
    out[5] = slot[kSlotSum0 + 1];
}

/* 0x51D740 (cdecl, five arguments; ret 0): CountLinked. The original's frame is kept as one byte array, addressed by the original's
   offsets (the frame base is the position after the three pushes; the loop body pushes one more dword, so the body's offsets are
   the frame offsets of the original plus four, and the port uses the frame offsets). The BlockList local sits at frame 0x68, so its
   count is the slot at 0x68 and its cells start at 0x70, as in the original. */
void RangeTally::CountLinked(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player)
{
    alignas(8) uint8_t frame[0x170] = {};
    auto at = [&frame](uint32_t off) -> uint32_t & { return *reinterpret_cast<uint32_t *>(frame + off); };

    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cellRec = game::map::Landscape::Get().TileIds();
    const uint16_t *tileA = game::map::Landscape::Get().TerritoryIndex();
    at(0x4C) = SectorOfRecord(cellRec[width * y + x]);

    auto *rc = reinterpret_cast<game::map::BlockList *>(frame + 0x68);
    rc->Collect(x, y, radius);
    at(0x20) = game::ai::AIMaskTables::PlayerMasks()[player];

    const int32_t count = static_cast<int32_t>(rc->count);
    for (int32_t i = 0; i < count; ++i) {
        const int32_t cx = rc->cells[i].x;
        const int32_t cy = rc->cells[i].y;
        uint32_t id = game::map::CellObjectRecord::At(static_cast<uint32_t>((cy << 6) + cx)).firstObjectId;
        while (id != 0) {
            const game::simulation::ObjectBase *obj = ObjectOfId(id);
            at(0x3C) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
            const game::simulation::ObjectClass type = obj->FlagClass();
            if (type == game::simulation::ObjectClass::Building) {
                const uint32_t pos = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(obj)->point4C);
                const int32_t row = static_cast<int32_t>(pos) >> 16;
                const int32_t col = static_cast<int32_t>(pos & 0xFFFFu);
                if (SectorOfRecord(tileA[width * row + col]) == at(0x4C)) {
                    const int32_t dx = col - x;
                    const int32_t dy = row - y;
                    const int32_t dist = game::map::HexDistance(dx, dy);
                    if (dist <= radius) {
                        const uint32_t g = obj->Player();
                        const int32_t bit = static_cast<int32_t>(1u << (g & 31u)) >> 1;
                        const uint32_t notAlly = (static_cast<uint32_t>(bit) & at(0x20)) != 0 ? 0u : 1u;
                        const uint32_t own = g == static_cast<uint32_t>(player) ? 1u : 0u;
                        const uint32_t idx = own + 2u * notAlly;
                        at(0x30 + 4 * idx) += 1;
                        const uint32_t kind = obj->type;
                        uint32_t inc = 1;
                        if (kind == static_cast<uint32_t>(BuildingKind::Guardtowerbig))
                            inc = 2;
                        else if (kind == static_cast<uint32_t>(BuildingKind::Castle))
                            inc = 4;
                        at(0x40 + 4 * idx) += inc;

                        uint32_t n2 = 0, n3 = 0;
                        int32_t weight = 0;
                        if (obj->HasFlag(ObjectFlags::Bit25)) {
                            const auto *garrison = static_cast<const game::roles::buildings::CMilitaryBuildingRole *>(static_cast<const game::simulation::CBuilding *>(obj)->role);
                            const uint32_t begin = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(garrison->idsBegin));
                            const uint32_t end = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(garrison->idsEnd));
                            const int32_t m = begin != 0 ? static_cast<int32_t>(end - begin) >> 1 : 0;
                            for (int32_t j = 0; j < m; ++j) {
                                const uint32_t eid = *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(begin) + 2u * j);
                                if (eid == 0)
                                    continue;
                                const game::simulation::ObjectBase *o2 = ObjectOfId(eid);
                                const game::simulation::ObjectClass t2 = o2->FlagClass();
                                const uint32_t k2 = o2->type;
                                int32_t w = static_cast<int32_t>(static_cast<uint32_t>(game::movement::WalkTables::TypeValueB()[k2]) << 4);
                                if (dist > 12)
                                    w /= dist;
                                if (t2 == game::simulation::ObjectClass::Bowman) {
                                    ++n3;
                                    weight += 2 * w;
                                } else if (t2 == game::simulation::ObjectClass::Swordsman) {
                                    ++n2;
                                    weight += w;
                                }
                            }
                            at(0x50 + 4 * idx) += n3;
                            at(0x24 + 4 * idx) += n2;
                            at(0x5C + 4 * idx) += static_cast<uint32_t>(weight);
                        }
                        /* the object pointer is read back from its slot, as the original does after the list */
                        obj = reinterpret_cast<const game::simulation::ObjectBase *>(static_cast<uintptr_t>(at(0x3C)));
                    }
                }
            }
            id = obj->hdr.nextId;
        }
    }

    out[0] = at(0x34);
    out[1] = at(0x2C);
    out[2] = at(0x58);
    out[3] = at(0x60) + at(0x44);
}

} /* namespace game::astar */

void CC_CDECL S4R_RangeTally_Count(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player)
{
    game::astar::RangeTally::Count(out, x, y, radius, player);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_RangeTally_CountLinked(uint32_t *out, int32_t x, int32_t y, int32_t radius, int32_t player)
{
    game::astar::RangeTally::CountLinked(out, x, y, radius, player);
    S4R_NO_TAIL_JUMP();
}
