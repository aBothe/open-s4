/* MapGeneratorHost.hpp - the editor's host of the random map generator (engine::mapgenerator, the rebuilt MapGenerator.dll).
 * The original is an object whose first dword is the exe's vtable 0x445C0C; this class implements the interface with the
 * same nine slots. The comments give each original's address; the names of the slots are the interface's. */
#pragma once

#include <stdint.h>

#include "engine/mapgenerator/IMapGeneratorHost.hpp"
#include "msvc6.h"

namespace editor {
namespace views {

class MapGeneratorHost final : public engine::mapgenerator::IMapGeneratorHost {
public:
    /* slot 0, 0x411330: returns 2 */
    int32_t Slot0(int32_t unused) override;
    /* slot 1, 0x411310: returns 0, see the doubts of ToolCellFunctions.cpp */
    int32_t Init(uint32_t unused) override;
    /* slot 2, 0x411340: see the doubts of ToolCellFunctions.cpp */
    void MarkCellsByKindTable() override;
    /* slot 3, 0x41DF40: the map width */
    int32_t Side() override;
    /* slot 4, 0x411380: the ground grid */
    void *PrimaryGrid() override;
    /* slot 5, 0x411390: the cell info grid */
    void *SecondaryGrid() override;
    /* slot 6, 0x4113A0: adds an entry to the map object list */
    bool TryPlaceKind(uint32_t x, uint32_t y, uint32_t kind) override;
    /* slot 7, 0x4113E0: the setup steps of a player's start */
    void SetTablePair(int32_t index, int32_t valueA, int32_t valueB) override;
    /* slot 8, 0x411410: returns true here, unlike the game's host */
    bool ReturnFalse() override;
    /* the slot behind the original's nine; the editor frees the object itself */
    IMapGeneratorHost *ScalarDeletingDtor(uint32_t flags) override;
};

} // namespace views
} // namespace editor
