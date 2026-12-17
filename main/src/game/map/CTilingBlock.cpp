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
