/* game/map/CTilingBlock.cpp - see CTilingBlock.hpp */
#include "msvc6.h"
#include "game/map/CTilingBlock.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"

namespace game::map {

void CTilingBlock::Build(int32_t blockX, int32_t blockY)
{
    const uint32_t argFlags = ((((uint32_t)blockY & 0x10u) << 1) | ((uint32_t)blockX & 0x10u)) << 18;
    this->blockX = blockX;
    this->blockY = blockY;
    ownerlessCells = 0;
    blockedCells = 0;
    entryCount = 0;
    recordCount = 0;

    const uint32_t width = static_cast<uint32_t>(game::map::CTiling::GridWidth());
    const uint16_t *const ids = game::map::Landscape::Get().TerritoryIndex();
    /* the cell records (4 bytes per cell): byte +1 is the kind of the cell */
    const uint8_t *const cellRecords = game::map::CTiling::CellRecordTable();
    const uint8_t *const flagsOfTile = game::map::CTiling::CellFlagTable();
    const uint16_t *const bits = game::map::Landscape::Get().ShipWords();

    for (uint32_t row = 0; row < 16; ++row) {
        for (uint32_t column = 0; column < 16; ++column) {
            const uint32_t tile = ((uint32_t)blockY + row) * width + (uint32_t)blockX + column;
            const uint32_t owner = game::map::TileRecord::At(ids[tile]).OwningPlayer();
            const uint8_t kind = cellRecords[4u * tile + 1u];
            const uint32_t kindBits = (uint32_t)Landscape::KindFlags((uint32_t)kind) << 28;
            uint32_t cell = kindBits | (0x10u << owner) | owner | argFlags;
            const uint32_t slot = 16u * row + column;

            bool minus = false;
            if ((cell & 0x10000000u) != 0) {
                minus = (flagsOfTile[tile] & 1u) != 0;
            } else {
                ownerlessCells += 1;
                const uint32_t high = bits[tile] >> 8;
                if ((high & 4u) != 0) {
                    cell = (cell & 0xDFFFFFFFu) | 0x04000000u;
                } else {
                    minus = (high & 3u) != 0;
                }
            }
            if (minus) {
                blockedCells += 1;
                cells[slot] = 0xFFFFFFFFu;
            } else {
                cells[slot] = cell;
            }
        }
    }
}

void CTilingBlock::BuildFlagged(int32_t blockX, int32_t blockY)
{
    const uint32_t flagBits = (((((uint32_t)blockY & 0x10u) | 0x100u) << 1) | ((uint32_t)blockX & 0x10u)) << 18;
    this->blockX = blockX;
    this->blockY = blockY;
    ownerlessCells = 0;
    blockedCells = 0;
    entryCount = 0;
    recordCount = 0;

    const uint32_t width = static_cast<uint32_t>(game::map::CTiling::GridWidth());
    const uint8_t *const flags = game::map::CTiling::CellFlagTable();

    for (uint32_t row = 0; row < 16; ++row) {
        bool previousNeg = true; /* the flag al of the original: set at the start of each row */
        for (uint32_t column = 0; column < 16; ++column) {
            const uint32_t tile = ((uint32_t)blockY + row) * width + (uint32_t)blockX + column;
            const uint32_t slot = 16u * row + column;
            bool neg = (flags[tile] & 1u) != 0;
            if (!neg) {
                if (previousNeg) {
                    /* the offset table entries 1 .. 18 (byte offsets 4 .. 0x48), in order */
                    for (uint32_t entryOffset = 4u; entryOffset < 0x4Cu && !neg; entryOffset += 4u) {
                        const uint32_t off = static_cast<uint32_t>(game::map::CTiling::NeighbourOffset19(entryOffset));
                        neg = (flags[tile + off] & 1u) != 0;
                    }
                } else {
                    /* the five indices at 0x5F91A0 (byte offsets 0 .. 0x10); each selects an entry of the offset table */
                    for (uint32_t indexOffset = 0u; indexOffset < 0x14u && !neg; indexOffset += 4u) {
                        const uint32_t off = static_cast<uint32_t>(
                            game::map::CTiling::NeighbourOffset19(4u * game::map::CTiling::NeighbourSlotIndex(indexOffset)));
                        neg = (flags[tile + off] & 1u) != 0;
                    }
                }
            }
            cells[slot] = neg ? 0xFFFFFFFFu : flagBits;
            previousNeg = neg;
        }
    }
}

void CTilingBlock::AssignIndices(uint32_t base)
{
    indexCount = 0;
    const int32_t count = recordCount;
    for (int32_t i = 0; i < count; ++i) {
        if (records[i].count > 0) {
            recordIndices[i] = base + static_cast<uint32_t>(indexCount);
            indexCount = static_cast<int32_t>(static_cast<uint32_t>(indexCount) + 1u);
        } else {
            recordIndices[i] = 0;
        }
    }
}

/* 0x51FB50 (cdecl, no arguments, plain ret) */
void CTilingBlock::ClearLists()
{
    for (uint32_t i = 0; i < 0x80; ++i)
        Instance()->records[i].count = 0;
}

/* a new entry with the value and no record yet */
int32_t CTilingBlock::NewEntry(int32_t value)
{
    CTilingBlock &block = *Instance();
    const int32_t entry = block.entryCount;
    block.entryValues[entry] = value;
    block.entryRecords[entry] = -1;
    block.entryCount = entry + 1;
    return entry;
}

void CTilingBlock::ListPush(int32_t list, int32_t item)
{
    RecordList &record = Instance()->records[list];
    const int32_t n = record.count;
    record.entries[n] = item;
    record.count = n + 1;
}

/* closes a run: the entry gets the next record number, and the record holds the entry */
void CTilingBlock::CloseRun(int32_t node)
{
    CTilingBlock &block = *Instance();
    const int32_t record = block.recordCount;
    block.entryRecords[node] = record;
    block.records[record].count = 1;
    block.records[record].entries[0] = node;
    block.recordCount = record + 1;
}

void CTilingBlock::CloseRunIfOpen(int32_t node)
{
    if (Instance()->entryRecords[node] < 0) {
        CloseRun(node);
    }
}

/* 0x51FD80 (cdecl, no arguments): the runs of equal cells get entries. The labels of each cell go to the label grid; a
   run that is joined to a label above or to the left merges through Join, and a closed run gets its record through
   CloseRun. */
void CTilingBlock::LabelComponents()
{
    const auto cell = [](uint32_t r, uint32_t c) { return static_cast<int32_t>(Instance()->cells[16u * r + c]); };
    const auto label = [](uint32_t r, uint32_t c) { return Instance()->labels[16u * r + c]; };
    const auto setLabel = [](uint32_t r, uint32_t c, int32_t value) { Instance()->labels[16u * r + c] = value; };

    /* row 0: a run continues while the cell to the left has the same value */
    int32_t cur = -1;
    for (uint32_t c = 0; c < 16; ++c) {
        const int32_t v = cell(0, c);
        int32_t out;
        if (v >= 0) {
            if (cur < 0) {
                cur = NewEntry(v);
            } else if (v != cell(0, c - 1)) {
                CloseRun(cur);
                cur = NewEntry(v);
            }
            out = cur;
        } else {
            if (cur >= 0) {
                CloseRun(cur);
            }
            cur = -1;
            out = -1;
        }
        setLabel(0, c, out);
    }
    if (cur >= 0) {
        CloseRun(cur);
    }

    /* rows 1 to 15: a run also continues into the cell above, and the labels of the cells above are joined */
    for (uint32_t r = 1; r < 16; ++r) {
        const int32_t firstCellValue = cell(r, 0);
        if (firstCellValue < 0) {
            cur = -1;
        } else if (firstCellValue == cell(r - 1, 0)) {
            cur = label(r - 1, 0);
        } else {
            cur = NewEntry(firstCellValue);
        }
        setLabel(r, 0, cur);

        for (uint32_t c = 1; c < 16; ++c) {
            const int32_t v = cell(r, c);
            const int32_t upLeftIn = cell(r - 1, c - 1);
            const int32_t upIn = cell(r - 1, c);
            const int32_t upLeft = label(r - 1, c - 1);
            const int32_t upLabel = label(r - 1, c);
            int32_t out;
            if (v < 0) {
                if (cur >= 0) {
                    CloseRunIfOpen(cur);
                }
                cur = -1;
                out = -1;
            } else if (cur < 0) {
                if (v == upLeftIn) {
                    cur = upLeft;
                } else if (v == upIn) {
                    cur = upLabel;
                } else {
                    cur = NewEntry(v);
                }
                out = cur;
            } else {
                if (v != cell(r, c - 1)) {
                    CloseRunIfOpen(cur);
                    cur = NewEntry(v);
                }
                if (v == upLeftIn && cur != upLeft) {
                    Instance()->Join(cur, upLeft);
                } else if (v == upIn && cur != upLabel) {
                    Instance()->Join(cur, upLabel);
                }
                out = cur;
            }
            setLabel(r, c, out);
        }
        if (cur >= 0) {
            CloseRunIfOpen(cur);
        }
    }
}

void CTilingBlock::Join(int32_t joining, int32_t target)
{
    const int32_t ra = Instance()->entryRecords[target];
    const int32_t rb = Instance()->entryRecords[joining];
    if (rb < 0) {
        Instance()->entryRecords[joining] = ra;
        ListPush(ra, joining);
        return;
    }
    if (ra == rb) {
        return;
    }
    const int32_t lo = ra < rb ? ra : rb;
    const int32_t hi = ra < rb ? rb : ra;
    const int32_t n = Instance()->records[lo].count;
    for (int32_t i = 0; i < n; ++i) {
        const int32_t x = Instance()->records[lo].entries[i];
        Instance()->entryRecords[x] = hi;
        ListPush(hi, x);
    }
    if (lo < Instance()->recordCount) {
        Instance()->records[lo].count = 0;
    } else {
        Instance()->recordCount -= 1;
    }
}

/* 0x5200B0 (cdecl, one stack argument, plain ret): the grid is pass (the pointer at 0x9A4124 + 4 * pass). The block origin
   is blockX, blockY. */
void CTilingBlock::Publish(uint32_t pass)
{
    CTilingBlock *const block = Instance();
    block->AssignIndices(CTiling::TileCount() + 1u);
    game::map::CTiling::ReserveTiles(block->indexCount);

    const int32_t blockX = block->blockX;
    const int32_t blockY = block->blockY;
    const uint32_t width = static_cast<uint32_t>(CTiling::GridWidth());
    uint16_t *const grid = CTiling::TileIdGrid(pass);

    for (uint32_t i = 0; i < 0x80u; ++i) {
        block->centreSums[i].countAndColumns = 0;
        block->centreSums[i].rows = 0;
    }

    for (uint32_t row = 0; row < 16; ++row) {
        for (uint32_t column = 0; column < 16; ++column) {
            uint16_t *const cell = grid + (static_cast<uint32_t>(blockY) + row) * width + static_cast<uint32_t>(blockX) + column;
            const int32_t label = block->labels[16u * row + column];
            if (label < 0) {
                continue;
            }
            const int32_t record = block->entryRecords[label];
            *cell = static_cast<uint16_t>(block->recordIndices[record]);
            CentreSum &sum = block->centreSums[record];
            sum.countAndColumns = static_cast<int32_t>(static_cast<uint32_t>(sum.countAndColumns) + column + 0x100000u);
            sum.rows = static_cast<int32_t>(static_cast<uint32_t>(sum.rows) + row);
        }
    }

    const int32_t records = block->recordCount;
    for (int32_t i = 0; i < records; ++i) {
        if (block->records[i].count <= 0) {
            continue;
        }
        const int32_t packed = block->centreSums[i].countAndColumns;
        const int32_t count = packed >> 20;
        /* no check for a zero count: the original divides here as well */
        const int32_t yCentre = block->centreSums[i].rows / count + blockY;
        const int32_t xCentre = (packed & 0xFFFFF) / count;
        const uint32_t pos = static_cast<uint32_t>(xCentre) + static_cast<uint32_t>(blockX) + (static_cast<uint32_t>(yCentre) << 16);

        /* the kind of the record: the value of the first entry of its list */
        const uint32_t kind = static_cast<uint32_t>(block->entryValues[block->records[i].entries[0]]);
        const int32_t value = static_cast<int32_t>(block->recordIndices[i]);
        const uint32_t found = game::map::CTiling::FindNeighbour(pos, value, pass);

        const uint32_t clamped = count < 0 ? 0u : (count > 0x100 ? 0x100u : static_cast<uint32_t>(count));
        TileRecord &record = TileRecord::At(static_cast<uint32_t>(value));
        record.SetPosition(MapPosition(static_cast<int>(found)));
        record.SetFlags((kind & 0xFFC01FFFu) | (clamped << 13));
    }
}

} // namespace game::map

void CC_THISCALL S4R_CTilingBlock_Build(game::map::CTilingBlock *self, int32_t blockX, int32_t blockY)
{
    self->Build(blockX, blockY);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_BuildFlagged(game::map::CTilingBlock *self, int32_t blockX, int32_t blockY)
{
    self->BuildFlagged(blockX, blockY);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_AssignIndices(game::map::CTilingBlock *self, uint32_t base)
{
    self->AssignIndices(base);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_Join(game::map::CTilingBlock *self, int32_t joining, int32_t target)
{
    self->Join(joining, target);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CTilingBlock_LabelComponents()
{
    game::map::CTilingBlock::LabelComponents();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CTilingBlock_Publish(uint32_t pass)
{
    game::map::CTilingBlock::Publish(pass);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CTilingBlock_ClearLists()
{
    game::map::CTilingBlock::ClearLists();
    S4R_NO_TAIL_JUMP();
}
