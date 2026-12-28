/* game/map/CTilingBlock.cpp - see CTilingBlock.hpp */
#include "s4.h"
#include "game/map/CTilingBlock.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"

namespace game::map {

void CTilingBlock::Build(int32_t blockX, int32_t blockY)
{
    const uint32_t argFlags = ((((uint32_t)blockY & 0x10u) << 1) | ((uint32_t)blockX & 0x10u)) << 18;
    words[0] = (uint32_t)blockX;
    words[1] = (uint32_t)blockY;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;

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
            const uint32_t slot = 6u + 16u * row + column;

            bool minus = false;
            if ((cell & 0x10000000u) != 0) {
                minus = (flagsOfTile[tile] & 1u) != 0;
            } else {
                words[2] += 1;
                const uint32_t high = bits[tile] >> 8;
                if ((high & 4u) != 0) {
                    cell = (cell & 0xDFFFFFFFu) | 0x04000000u;
                } else {
                    minus = (high & 3u) != 0;
                }
            }
            if (minus) {
                words[3] += 1;
                words[slot] = 0xFFFFFFFFu;
            } else {
                words[slot] = cell;
            }
        }
    }
}

void CTilingBlock::BuildFlagged(int32_t blockX, int32_t blockY)
{
    const uint32_t flagBits = (((((uint32_t)blockY & 0x10u) | 0x100u) << 1) | ((uint32_t)blockX & 0x10u)) << 18;
    words[0] = (uint32_t)blockX;
    words[1] = (uint32_t)blockY;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;

    const uint32_t width = static_cast<uint32_t>(game::map::CTiling::GridWidth());
    const uint8_t *const flags = game::map::CTiling::CellFlagTable();

    for (uint32_t row = 0; row < 16; ++row) {
        bool previousNeg = true; /* the flag al of the original: set at the start of each row */
        for (uint32_t column = 0; column < 16; ++column) {
            const uint32_t tile = ((uint32_t)blockY + row) * width + (uint32_t)blockX + column;
            const uint32_t slot = 6u + 16u * row + column;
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
            words[slot] = neg ? 0xFFFFFFFFu : flagBits;
            previousNeg = neg;
        }
    }
}

void CTilingBlock::AssignIndices(uint32_t base)
{
    uint8_t *const object = reinterpret_cast<uint8_t *>(this);
    uint32_t *const counter = reinterpret_cast<uint32_t *>(object + 0x8C18);
    *counter = 0;
    const int32_t count = (int32_t)words[5];
    for (int32_t i = 0; i < count; ++i) {
        const int32_t *const entry = reinterpret_cast<const int32_t *>(object + 0xC18 + 0x100 * (uint32_t)i);
        uint32_t *const out = reinterpret_cast<uint32_t *>(object + 0x8C1C) + i;
        if (*entry > 0) {
            *out = base + *counter;
            *counter += 1;
        } else {
            *out = 0;
        }
    }
}

/* The object at 0x8348C0 as dwords, by byte offset: 0x14 is the count (the record counter), 0x18 the cell grid, 0x418
   the label grid, 0x818 the node table, 0xA18 the entry values, and 0xC18 + 0x100 * k the list or record k. */
/* 0x51FB50 (cdecl, no arguments, plain ret) */
void CTilingBlock::ClearLists()
{
    for (uint32_t i = 0; i < 0x80; ++i)
        Word(0xC18 + 0x100 * i) = 0;
}

int32_t &CTilingBlock::Word(uint32_t offset)
{
    return GAME_VAR(int32_t, reinterpret_cast<uintptr_t>(CTilingBlock::Instance()) + offset);
}

/* a new entry (the counter at +0x10) with the value and an unset node */
int32_t CTilingBlock::NewEntry(int32_t value)
{
    const int32_t entry = Word(0x10);
    Word(0xA18u + 4u * (uint32_t)entry) = value;
    Word(0x818u + 4u * (uint32_t)entry) = -1;
    Word(0x10) = entry + 1;
    return entry;
}

void CTilingBlock::ListPush(int32_t list, int32_t item)
{
    const uint32_t head = 0xC18u + 0x100u * (uint32_t)list;
    const int32_t n = Word(head);
    Word(head + 4u + 4u * (uint32_t)n) = item;
    Word(head) = n + 1;
}

/* closes a run: the node gets the next record number, and the record holds the node */
void CTilingBlock::CloseRun(int32_t node)
{
    const int32_t record = Word(0x14);
    Word(0x818u + 4u * (uint32_t)node) = record;
    Word(0xC18u + 0x100u * (uint32_t)record) = 1;
    Word(0xC1Cu + 0x100u * (uint32_t)record) = node;
    Word(0x14) = record + 1;
}

void CTilingBlock::CloseRunIfOpen(int32_t node)
{
    if (Word(0x818u + 4u * (uint32_t)node) < 0) {
        CloseRun(node);
    }
}

/* 0x51FD80 (cdecl, no arguments): the runs of equal cells get entries (values at +0xA18, nodes at +0x818). The
   labels of each cell go to the grid at +0x418; a run that is joined to a label above or to the left merges through
   Join, and a closed run gets its record through CloseRun. */
void CTilingBlock::LabelComponents()
{
    const auto cell = [](uint32_t r, uint32_t c) { return Word(0x18u + 0x40u * r + 4u * c); };
    const auto label = [](uint32_t r, uint32_t c) { return Word(0x418u + 0x40u * r + 4u * c); };
    const auto setLabel = [](uint32_t r, uint32_t c, int32_t value) { Word(0x418u + 0x40u * r + 4u * c) = value; };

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
    const int32_t ra = Word(0x818u + 4u * (uint32_t)target);
    const int32_t rb = Word(0x818u + 4u * (uint32_t)joining);
    if (rb < 0) {
        Word(0x818u + 4u * (uint32_t)joining) = ra;
        ListPush(ra, joining);
        return;
    }
    if (ra == rb) {
        return;
    }
    const int32_t lo = ra < rb ? ra : rb;
    const int32_t hi = ra < rb ? rb : ra;
    const int32_t n = Word(0xC18u + 0x100u * (uint32_t)lo);
    for (int32_t i = 0; i < n; ++i) {
        const int32_t x = Word(0xC1Cu + 0x100u * (uint32_t)lo + 4u * (uint32_t)i);
        Word(0x818u + 4u * (uint32_t)x) = hi;
        ListPush(hi, x);
    }
    if (lo < Word(0x14)) {
        Word(0xC18u + 0x100u * (uint32_t)lo) = 0;
    } else {
        Word(0x14) -= 1;
    }
}

/* 0x5200B0 (cdecl, one stack argument, plain ret): the grid is pass (the pointer at 0x9A4124 + 4 * pass). The block origin
   is words[0] (x) and words[1] (y). The accumulators of an entry are two dwords at 0x8E1C + 8 * entry: the count (bits 20 and
   up) with the sum of the columns (low 20 bits), and the sum of the rows. */
void CTilingBlock::Publish(uint32_t pass)
{
    CTilingBlock *const block = Instance();
    block->AssignIndices(CTiling::TileCount() + 1u);
    game::map::CTiling::ReserveTiles(Word(0x8C18u));

    const int32_t blockX = Word(0);
    const int32_t blockY = Word(4);
    const uint32_t width = static_cast<uint32_t>(CTiling::GridWidth());
    uint16_t *const grid = CTiling::TileIdGrid(pass);

    for (uint32_t i = 0; i < 0x100u; ++i) {
        Word(0x8E1Cu + 4u * i) = 0;
    }

    for (uint32_t row = 0; row < 16; ++row) {
        for (uint32_t column = 0; column < 16; ++column) {
            uint16_t *const cell = grid + (static_cast<uint32_t>(blockY) + row) * width + static_cast<uint32_t>(blockX) + column;
            const int32_t label = Word(0x418u + 0x40u * row + 4u * column);
            if (label < 0) {
                continue;
            }
            const uint32_t entry = static_cast<uint32_t>(Word(0x818u + 4u * static_cast<uint32_t>(label)));
            *cell = static_cast<uint16_t>(Word(0x8C1Cu + 4u * entry));
            Word(0x8E1Cu + 8u * entry) = static_cast<int32_t>(static_cast<uint32_t>(Word(0x8E1Cu + 8u * entry)) + column + 0x100000u);
            Word(0x8E20u + 8u * entry) = static_cast<int32_t>(static_cast<uint32_t>(Word(0x8E20u + 8u * entry)) + row);
        }
    }

    const int32_t entries = Word(0x14);
    for (int32_t i = 0; i < entries; ++i) {
        const uint32_t item = static_cast<uint32_t>(i);
        if (Word(0xC18u + 0x100u * item) <= 0) {
            continue;
        }
        const int32_t packed = Word(0x8E1Cu + 8u * item);
        const int32_t count = packed >> 20;
        /* no check for a zero count: the original divides here as well */
        const int32_t yCentre = Word(0x8E20u + 8u * item) / count + blockY;
        const int32_t xCentre = (packed & 0xFFFFF) / count;
        const uint32_t pos = static_cast<uint32_t>(xCentre) + static_cast<uint32_t>(blockX) + (static_cast<uint32_t>(yCentre) << 16);

        /* the kind of the entry: the value at +0xA18 + 4 * k, k the first item of its list (+0xC1C + 0x100 * i) */
        const uint32_t kind = static_cast<uint32_t>(Word(0xA18u + 4u * static_cast<uint32_t>(Word(0xC1Cu + 0x100u * item))));
        const int32_t value = Word(0x8C1Cu + 4u * item);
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
