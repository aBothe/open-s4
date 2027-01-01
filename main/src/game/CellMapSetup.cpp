/* game/CellMapSetup.cpp - 0x4015E0 (cdecl, one stack argument: the map size in cells; plain ret 0). The name is a guess.
 *
 * The original, in order (size = the argument, cells = size * size, 32-bit):
 *   1. [0x6829AC] = cells; [0x6829A8] = size (Landscape::SizeGlobal).
 *   2. NeighbourStrides at 0x681E20: FillSixStrides(size); at 0x681E58: FillRingStrides(size).
 *   3. these pointers each get a new zeroed block (TileIds 0x681DFC: 2 bytes a cell; PassWords 0x68299C: 2; Cells 0x6829A0: 4;
 *      CellFlags 0x681CF0: 1; CellWords 0x681E08: 2; ObjectStore 0x6829A4: 2).
 *   4. LevelBytes 0x681E0C, StepFlags 0x681E04 and the global at 0x681E50 get a zeroed block of one byte a cell.
 *   5. the icon layer at 0x681CEC: the old TSparseMapU8 is released (scalar deleting destructor, slot 2, flag 1); then a block of
 *      0x2C bytes is allocated, the constructor 0x403060 runs on it (size, size, 0; returns this), and the pointer is stored.
 *      When the allocation gives NULL the pointer is stored as NULL and the constructor does not run.
 *
 * A block that a pointer held is freed (operator delete 0x5AFEF6) and the pointer cleared before the new block is allocated
 * (operator new 0x5B0242), as the original does. The original's exception frame around the constructor (handler 0x5B093B) is
 * reproduced by an UnwindGuard that frees the new block when the constructor throws; the handler's own code was not read.
 */
#include "game/map/LandscapeState.hpp"
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/CellMapSetup.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/NeighbourStrides.hpp"
#include "util/TSparseMapU8.hpp"
#include "game/movement/WalkTables.hpp"
#include "CWorldManager.hpp"

namespace game {

namespace {

/* replaces the block a pointer holds by a new zeroed block of bytes bytes: the old block is freed and the pointer cleared first */
template <class T>
void ReplaceZeroedBlock(T *&slot, uint32_t bytes)
{
    T *const old = slot;
    if (old != nullptr)
        msvc6::OperatorDelete(old);
    slot = nullptr;
    void *const block = msvc6::OperatorNew(bytes);
    __builtin_memset(block, 0, bytes);
    slot = static_cast<T *>(block);
}

} // namespace

/* 0x4015E0 (cdecl, one stack argument: the size; ret 0) */
void SetupCellMaps(int32_t size)
{
    const uint32_t cells = static_cast<uint32_t>(size) * static_cast<uint32_t>(size);

    /* 1. the cell count and the size */
    ::game::movement::WalkTables::CellLimit() = static_cast<int32_t>(cells);
    ::game::map::Landscape::SizeGlobal() = size;

    /* 2. the neighbour strides of the six neighbours and of the rings (NeighbourStrides objects without fields) */
    reinterpret_cast<::game::map::NeighbourStrides *>(::game::map::LandscapeState::Instance().nearStrides)->FillSixStrides(size);
    reinterpret_cast<::game::map::NeighbourStrides *>(::game::map::LandscapeState::Instance().ringStrides)->FillRingStrides(size);

    /* 3. the word and dword arrays of the cells */
    ::game::map::Landscape land = ::game::map::Landscape::Get();
    ReplaceZeroedBlock(land.TileIds(), cells * 2);
    ReplaceZeroedBlock(land.PassWords(), cells * 2);
    ReplaceZeroedBlock(land.Cells(), cells * 4);
    ReplaceZeroedBlock(land.CellFlags(), cells);
    ReplaceZeroedBlock(land.CellWords(), cells * 2);
    ReplaceZeroedBlock(land.ObjectStore(), cells * 2);

    /* 4. the byte arrays: the level bytes, the step flags and the global at 0x681E50 (CWorldManager::ChainTail) */
    ReplaceZeroedBlock(land.LevelBytes(), cells);
    ReplaceZeroedBlock(land.StepFlags(), cells);
    uint8_t *&chainTail = reinterpret_cast<uint8_t *&>(::CWorldManager::ChainTail());
    ReplaceZeroedBlock(chainTail, cells);

    /* 5. the icon layer: the old object is released (its destructor body, then the block: the scalar deleting destructor with flag 1),
     * then a new one is built in the block */
    util::TSparseMapU8 *&iconLayer = util::TSparseMapU8::IconLayer();
    if (iconLayer != nullptr) {
        iconLayer->util::TSparseMapU8::~TSparseMapU8();
        msvc6::OperatorDelete(iconLayer);
    }
    void *const block = msvc6::OperatorNew(0x2C);
    if (block == nullptr) {
        iconLayer = nullptr;
        return;
    }
    msvc6::UnwindGuard freeBlock([&] { msvc6::OperatorDelete(block); });
    util::TSparseMapU8 *const object = ::new (block) util::TSparseMapU8(static_cast<uint32_t>(size), static_cast<uint32_t>(size), 0);
    freeBlock.Dismiss();
    iconLayer = object;
}

} // namespace game

/* hook entry point for 0x4015E0 (cdecl, one stack argument; ret 0) */
void CC_CDECL S4R_SetupCellMaps_4015E0(int32_t size)
{
    game::SetupCellMaps(size);
}
