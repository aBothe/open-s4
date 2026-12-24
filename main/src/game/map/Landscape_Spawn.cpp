/**
 * @file Landscape_Spawn.cpp
 * @brief Landscape: the six helpers that grow a tree, a stone or a plant on a cell (Landscape.hpp), originals 0x437BA0, 0x437E10,
 *        0x437F80, 0x4380E0, 0x438240 and 0x4383A0 (cdecl, x and y, ret 0; the eax is the id of the new object, 0 when none).
 * @details
 *   Each helper reads the cell tables first (CellFlags, LevelBytes, ObjectStore) and the object of the cell's id, then takes
 *   the id (CObjectList::AllocId), then a block from the class's pool, and constructs the object from the source object (the
 *   constructors: CTree::Construct and CPlant::Construct are rebuilt, the stone constructor 0x412760 is called by its address).
 *   The block is released by the pool's release (0x412EE0, 0x412960 or 0x411DE0) when the constructor throws: the unwind action
 *   of the original's frame, as msvc6::UnwindGuard. The allocators 0x412E70, 0x4128F0 and 0x411D70 are the pool allocations of
 *   CTree, CStone and CPlant, called by their addresses (still original).
 *   Boundary: AllocId (rebuilt), the constructors and the pool functions above. The EH frames are the original's, with the
 *   scope tables 0x60F098 to 0x60F180 (one unwind action each).
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/CTree.hpp"
#include "game/objects/CPlant.hpp"

namespace game::map {

namespace {

using BlockAllocator = void *(CC_CDECL *)(int);
using BlockRelease   = void(CC_CDECL *)(void *);
/* CStone's constructor 0x412760 (thiscall, four stack arguments: the source, the id, x, y; ret 0x10). Not rebuilt. */
using StoneConstructor = void *(CC_THISCALL *)(void *, const game::simulation::CDecoObject *, int, int, int);

const auto kAllocTree      = reinterpret_cast<BlockAllocator>(0x00412E70); /* still original: the allocation pool of CTree */
const auto kReleaseTree    = reinterpret_cast<BlockRelease>(0x00412EE0);   /* still original: the release of a CTree block (unwind) */
const auto kAllocStone     = reinterpret_cast<BlockAllocator>(0x004128F0); /* still original: the allocation pool of CStone */
const auto kReleaseStone   = reinterpret_cast<BlockRelease>(0x00412960);   /* still original: the release of a CStone block (unwind) */
const auto kConstructStone = reinterpret_cast<StoneConstructor>(0x00412760); /* still original: CStone::Construct */
const auto kAllocPlant     = reinterpret_cast<BlockAllocator>(0x00411D70); /* still original: the allocation pool of CPlant */
const auto kReleasePlant   = reinterpret_cast<BlockRelease>(0x00411DE0);   /* still original: the release of a CPlant block (unwind) */

constexpr int kTreeSize  = 0x50; /* CTree */
constexpr int kStoneSize = 0x48; /* CStone */
constexpr int kPlantSize = 0x50; /* CPlant */

/* The common part of the six: the id first (CObjectList::AllocId), then the block, then the constructor on it; the block is
   released when the constructor throws. The id is returned in every case, also when no block was taken (as the original does). */
template <class Construct>
int32_t SpawnObject(BlockAllocator allocate, BlockRelease release, int size, Construct construct)
{
    const int32_t id = game::simulation::CObjectList::Instance().AllocId();
    void *const block = allocate(size);
    msvc6::UnwindGuard onThrow([&] { release(block); });
    if (block != nullptr)
        construct(block, id);
    onThrow.Dismiss();
    return id;
}

/* The deco object of the cell's id for a plant: the object must be a deco object (kind 0x20) of the given type, with bit 25 set and
   buildOver set (the original's order of the tests; all are reads). Null when any test fails. The object table entry is not checked
   for null (as in the original). */
template <class IsType>
const game::simulation::CDecoObject *PlantSourceAt(int32_t cell, IsType isType)
{
    const uint16_t objectId = Landscape::Get().ObjectStore()[cell];
    if (objectId == 0)
        return nullptr;
    const auto *const source = static_cast<const game::simulation::CDecoObject *>(game::simulation::CObjectList::Instance()[objectId]);
    if (source->kind != game::simulation::ObjectKind::DecoObject)
        return nullptr;
    if (!isType(source->type))
        return nullptr;
    if (!source->HasFlag(game::simulation::ObjectFlags::Bit25))
        return nullptr;
    if (static_cast<uint8_t>(source->buildOver) == 0)
        return nullptr;
    return source;
}

int32_t GrowPlant(int32_t x, int32_t y, const game::simulation::CDecoObject *source)
{
    return SpawnObject(kAllocPlant, kReleasePlant, kPlantSize, [&](void *block, int32_t id) {
        S4R_CPlant_Construct(static_cast<game::simulation::CPlant *>(block), source, id, x, y);
    });
}

} /* namespace */

/* 0x437BA0. A tree grows from the cell's object when the cell's flag byte has no 0x24 bits and its level nibble is 0x70. The
   object of the id is read without a null check, and its buildOver must be set. */
int32_t Landscape::GrowTree(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.CellFlags()[cell] & 0x24u) != 0)
        return 0;
    if ((land.LevelBytes()[cell] & 0xF0u) != 0x70u)
        return 0;
    const uint16_t objectId = land.ObjectStore()[cell];
    if (objectId == 0)
        return 0;
    const auto *const source = static_cast<const game::simulation::CDecoObject *>(game::simulation::CObjectList::Instance()[objectId]);
    if (static_cast<uint8_t>(source->buildOver) == 0)
        return 0;
    return SpawnObject(kAllocTree, kReleaseTree, kTreeSize, [&](void *block, int32_t id) {
        S4R_CTree_Construct(static_cast<game::simulation::CTree *>(block), source, id, x, y);
    });
}

/* 0x437E10. A stone grows when the flag byte has no 4 bit and the level nibble is 0x60; the cell's object (null is 0) has buildOver set. */
int32_t Landscape::GrowStone(int32_t x, int32_t y)
{
    const Landscape land = Get();
    const int32_t cell = y * land.Size() + x;
    if ((land.CellFlags()[cell] & 4u) != 0)
        return 0;
    if ((land.LevelBytes()[cell] & 0xF0u) != 0x60u)
        return 0;
    const uint16_t objectId = land.ObjectStore()[cell];
    /* no test of the id: the table entry is read and tested for null, also for id 0 */
    const auto *const source = static_cast<const game::simulation::CDecoObject *>(game::simulation::CObjectList::Instance()[objectId]);
    if (source == nullptr || static_cast<uint8_t>(source->buildOver) == 0)
        return 0;
    return SpawnObject(kAllocStone, kReleaseStone, kStoneSize, [&](void *block, int32_t id) {
        kConstructStone(block, source, id, x, y);
    });
}

/* 0x437F80: a plant from a deco object of type 0xA2 (see PlantSourceAt). */
int32_t Landscape::GrowPlantA2(int32_t x, int32_t y)
{
    const int32_t cell = Get().Size() * y + x;
    const auto *const source = PlantSourceAt(cell, [](uint16_t type) { return type == 0xA2u; });
    if (source == nullptr)
        return 0;
    return GrowPlant(x, y, source);
}

/* 0x4380E0: a plant from a deco object of type 0xD1 or 0xD2. */
int32_t Landscape::GrowPlantD1D2(int32_t x, int32_t y)
{
    const int32_t cell = Get().Size() * y + x;
    const auto *const source = PlantSourceAt(cell, [](uint16_t type) { return type == 0xD1u || type == 0xD2u; });
    if (source == nullptr)
        return 0;
    return GrowPlant(x, y, source);
}

/* 0x438240: a plant from a deco object of type 0xD3. */
int32_t Landscape::GrowPlantD3(int32_t x, int32_t y)
{
    const int32_t cell = Get().Size() * y + x;
    const auto *const source = PlantSourceAt(cell, [](uint16_t type) { return type == 0xD3u; });
    if (source == nullptr)
        return 0;
    return GrowPlant(x, y, source);
}

/* 0x4383A0: a plant from a deco object of type 0xFF. */
int32_t Landscape::GrowPlantFF(int32_t x, int32_t y)
{
    const int32_t cell = Get().Size() * y + x;
    const auto *const source = PlantSourceAt(cell, [](uint16_t type) { return type == 0xFFu; });
    if (source == nullptr)
        return 0;
    return GrowPlant(x, y, source);
}

} /* namespace game::map */

/* the hook entries of the six helpers (cdecl, two arguments; ret 0) */
int32_t CC_CDECL S4R_Landscape_GrowTree(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowTree(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_GrowStone(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowStone(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_GrowPlantA2(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowPlantA2(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_GrowPlantD1D2(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowPlantD1D2(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_GrowPlantD3(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowPlantD3(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_CDECL S4R_Landscape_GrowPlantFF(int32_t x, int32_t y)
{
    const int32_t result = game::map::Landscape::GrowPlantFF(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
