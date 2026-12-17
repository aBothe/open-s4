/* game/map/CTilingBlock.cpp - see CTilingBlock.hpp */
#include "s4.h"
#include "game/map/CTilingBlock.hpp"

namespace game::map {

void CTilingBlock::Build(int32_t a0, int32_t a1)
{
    const uint32_t argFlags = ((((uint32_t)a1 & 0x10u) << 1) | ((uint32_t)a0 & 0x10u)) << 18;
    words[0] = (uint32_t)a0;
    words[1] = (uint32_t)a1;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;

    const uint32_t width = GAME_VAR(uint32_t, 0x009A4134);
    const uint16_t *const ids = GAME_VAR(const uint16_t *, 0x009A4124);
    const uint32_t *const kinds = GAME_VAR(const uint32_t *, 0x009A413C);
    const uint8_t *const flagsOfTile = GAME_VAR(const uint8_t *, 0x009A4140);
    const uint16_t *const bits = GAME_VAR(const uint16_t *, 0x00A094C8);

    for (uint32_t row = 0; row < 16; ++row) {
        for (uint32_t column = 0; column < 16; ++column) {
            const uint32_t tile = ((uint32_t)a1 + row) * width + (uint32_t)a0 + column;
            const uint32_t owner = GAME_VAR(uint32_t, 0x009040F8u + 20u * (uint32_t)ids[tile]) & 0xFu;
            const uint8_t kind = reinterpret_cast<const uint8_t *>(kinds)[4u * tile + 1u];
            const uint32_t kindBits = (uint32_t)GAME_VAR(uint8_t, 0x00681CF8u + (uint32_t)kind) << 28;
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

void CTilingBlock::BuildFlagged(int32_t a0, int32_t a1)
{
    const uint32_t flagBits = (((((uint32_t)a1 & 0x10u) | 0x100u) << 1) | ((uint32_t)a0 & 0x10u)) << 18;
    words[0] = (uint32_t)a0;
    words[1] = (uint32_t)a1;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
    words[5] = 0;

    const uint32_t width = GAME_VAR(uint32_t, 0x009A4134);
    const uint8_t *const flags = GAME_VAR(const uint8_t *, 0x009A4140);

    for (uint32_t row = 0; row < 16; ++row) {
        bool previousNeg = true; /* the flag al of the original: set at the start of each row */
        for (uint32_t column = 0; column < 16; ++column) {
            const uint32_t tile = ((uint32_t)a1 + row) * width + (uint32_t)a0 + column;
            const uint32_t slot = 6u + 16u * row + column;
            bool neg = (flags[tile] & 1u) != 0;
            if (!neg) {
                if (previousNeg) {
                    for (uint32_t addr = 0x0083DAE0u; addr < 0x0083DB28u && !neg; addr += 4u) {
                        const uint32_t off = GAME_VAR(uint32_t, addr);
                        neg = (flags[tile + off] & 1u) != 0;
                    }
                } else {
                    for (uint32_t addr = 0x005F91A0u; addr < 0x005F91B4u && !neg; addr += 4u) {
                        const uint32_t off = GAME_VAR(uint32_t, 0x0083DADCu + 4u * GAME_VAR(uint32_t, addr));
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
int32_t &CTilingBlock::Word(uint32_t offset)
{
    return GAME_VAR(int32_t, 0x008348C0u + offset);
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
        const int32_t v0 = cell(r, 0);
        if (v0 < 0) {
            cur = -1;
        } else if (v0 == cell(r - 1, 0)) {
            cur = label(r - 1, 0);
        } else {
            cur = NewEntry(v0);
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

void CTilingBlock::Join(int32_t p1, int32_t p2)
{
    const int32_t ra = Word(0x818u + 4u * (uint32_t)p2);
    const int32_t rb = Word(0x818u + 4u * (uint32_t)p1);
    if (rb < 0) {
        Word(0x818u + 4u * (uint32_t)p1) = ra;
        ListPush(ra, p1);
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

} // namespace game::map

void CC_THISCALL S4R_CTilingBlock_Build(game::map::CTilingBlock *self, int32_t a0, int32_t a1)
{
    self->Build(a0, a1);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_BuildFlagged(game::map::CTilingBlock *self, int32_t a0, int32_t a1)
{
    self->BuildFlagged(a0, a1);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_AssignIndices(game::map::CTilingBlock *self, uint32_t base)
{
    self->AssignIndices(base);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CTilingBlock_Join(game::map::CTilingBlock *self, int32_t p1, int32_t p2)
{
    self->Join(p1, p2);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CTilingBlock_LabelComponents()
{
    game::map::CTilingBlock::LabelComponents();
    S4R_NO_TAIL_JUMP();
}
