/**
 * @file CFogging.cpp
 * @brief -
 * @details
 *   the rebuilt methods of CFogging (CFogging.hpp): the reset, and the cell visibility test that the view and the
 *   sound manager call through the vtable (VFUNC index 8 = byte offset 0x20).
 */

/* CFogging.cpp - the rebuilt methods of CFogging (CFogging.hpp) */
#include "s4.h"
#include "game/CFogging.hpp"
#include "util/GameHeap.hpp"
using game::CFogging;
using game::FogCell;
using game::FogRule;

#define MAP_WIDTH GAME_VAR(int, 0x006829A8) /* the map width in cells (the map is square) */

/* the game's free (cdecl, one argument), see CAIAgent.cpp */
static void GameFree(void *p)
{
    ((void(CC_CDECL *)(void *))0x005AFEF6)(p);
}

/* 0x51ad90 (ret 0): clears the state; the grid and the rule go to zero, the two heap blocks are freed */
void CFogging::Reset()
{
    unknownFlag04 = 0;
    cells         = NULL;
    cellLevels    = NULL;
    ruleMode      = FogRuleNone;
    unknown14     = 0;
    if (heapBlock28 != NULL) {
        GameFree(heapBlock28);
        heapBlock28 = NULL;
    }
    if (heapBlock2C != NULL) {
        GameFree(heapBlock2C);
        heapBlock2C = NULL;
    }
    unknownFlag4C = 0;
    unknownFlag4D = 0;
    unknownFlag4E = 0;
}

/* 0x51b630 (ret 8): the cell (x, y) is visible when the level picked by the rule is below 3. The state byte of the
   cell has two 3-bit levels: primaryLevel (bits 0-2) and secondaryLevel (bits 3-5). The rule picks the secondary one
   with FogRuleSwitchOnCounter (switchCounter >= 15) or FogRuleSwitchOnRow (y > switchRow). The other rules, and
   FogRuleNone with a grid, see every cell. No grid: nothing is visible. */
bool CFogging::IsCellVisible(int x, int y)
{
    const int W = MAP_WIDTH;
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)W)
        return false;
    if (cells == NULL)
        return false;

    const FogCell &cell = cells[W * y + x];
    const unsigned primaryLevel   = cell.state & 7u;
    const unsigned secondaryLevel = (cell.state >> 3) & 7u;

    unsigned level;
    switch (ruleMode) {
    case FogRuleSwitchOnCounter:
        level = ((unsigned)switchCounter >= 15u) ? secondaryLevel : primaryLevel;
        break;
    case FogRuleSwitchOnRow:
        level = (y > switchRow) ? secondaryLevel : primaryLevel;
        break;
    default:
        return true;
    }
    return level < 3u;
}

/* 0x51a650 (ret 4): the level of every cell: 7 for a zero argument, else 0; the state's bits 6-7 are kept */
void CFogging::FillLevels(int arg)
{
    const int n = MAP_WIDTH * MAP_WIDTH;
    S4R_Log("CFogging::FillLevels(%d): %d cells, grid %p", arg, n, (void *)cells);
    if (cells == NULL)
        return;
    const uint8_t level = arg ? 0 : 7;
    const uint8_t value = (uint8_t)(level | (level << 3));
    for (int i = 0; i < n; i++)
        cells[i].state = (uint8_t)((cells[i].state & 0xC0) | value);
}

/* 0x51a310 (ret 4) */
uint32_t CFogging::CellLevelsPrimary(int index)
{
    return cellLevels[index] & 7u;
}

/* 0x51a320 (ret 4) */
uint32_t CFogging::CellLevelsSecondary(int index)
{
    return (cellLevels[index] >> 3) & 7u;
}

/* 0x51a340 (ret 4): no grid gives 0 (the original would read a null pointer) */
uint32_t CFogging::GridPrimary(int index)
{
    if (cells == NULL)
        return 0;
    return cells[index].state & 7u;
}

/* 0x51a360 (ret 4): no grid gives 0 */
uint32_t CFogging::GridSecondary(int index)
{
    if (cells == NULL)
        return 0;
    return (cells[index].state >> 3) & 7u;
}

/* 0x51a380 (ret 0) */
bool CFogging::HeapBlock28Ready()
{
    if (heapBlock28 == NULL)
        return false;
    return (*(uint8_t *)heapBlock28 & 1u) != 0;
}

/* 0x51a3a0 (ret 4): the first dword of the block is ((width << 4) + base) << 4 + (seed & 0xFF) * 0x9745935, where
   base is the dword at 0x8076c8; the second dword is ((first >> 2) + 0x3954857) ^ 0x865f5f29. No block: nothing. */
void CFogging::StoreHeapBlock28Key(uint32_t seed)
{
    if (heapBlock28 == NULL)
        return;
    const uint32_t width = (uint32_t)MAP_WIDTH;
    const uint32_t base  = GAME_VAR(uint32_t, 0x008076C8);
    uint32_t first = ((width << 4) + base) << 4;
    first += (seed & 0xFFu) * 0x9745935u;
    uint32_t *block = (uint32_t *)heapBlock28;
    block[0] = first;
    block[1] = ((first >> 2) + 0x3954857u) ^ 0x865F5F29u;
}

/* 0x51a3f0 (ret 4): flag4E is set when flag4D changes */
void CFogging::SetFlag4D(uint32_t value)
{
    const uint8_t v = (uint8_t)value;
    if (unknownFlag4D != v) {
        unknownFlag4D = v;
        unknownFlag4E = 1;
    }
}

/* 0x51a410 (ret 0): flag4C takes flag4D; flag4 and flag4E are cleared; then the update (vfunc 4) runs as a tail call */
void CFogging::CommitFlag4D()
{
    unknownFlag04 = 0;
    unknownFlag4E = 0;
    unknownFlag4C = unknownFlag4D;
    ((void(CC_THISCALL *)(void *))VFUNC(this, 4))(this);
}

/* 0x51a430 (ret 4) */
void CFogging::SetByte34(uint32_t value)
{
    byte34      = (uint8_t)value;
    unknown38   = 0;
    sectorRow3C = 0;
}

/* 0x51a450 (ret 0): signed compare of the sector row with the width / 16 */
bool CFogging::SectorRowsDone()
{
    const int rows = MAP_WIDTH >> 4;
    return sectorRow3C >= rows;
}

uint32_t CC_THISCALL S4R_CFogging_CellLevelsPrimary(CFogging *self, int index) { return self->CellLevelsPrimary(index); }
uint32_t CC_THISCALL S4R_CFogging_CellLevelsSecondary(CFogging *self, int index) { return self->CellLevelsSecondary(index); }
uint32_t CC_THISCALL S4R_CFogging_GridPrimary(CFogging *self, int index) { return self->GridPrimary(index); }
uint32_t CC_THISCALL S4R_CFogging_GridSecondary(CFogging *self, int index) { return self->GridSecondary(index); }
bool CC_THISCALL S4R_CFogging_HeapBlock28Ready(CFogging *self) { return self->HeapBlock28Ready(); }
void CC_THISCALL S4R_CFogging_StoreHeapBlock28Key(CFogging *self, uint32_t seed) { self->StoreHeapBlock28Key(seed); }
void CC_THISCALL S4R_CFogging_SetFlag4D(CFogging *self, uint32_t value) { self->SetFlag4D(value); }
void CC_THISCALL S4R_CFogging_CommitFlag4D(CFogging *self) { self->CommitFlag4D(); }
void CC_THISCALL S4R_CFogging_SetByte34(CFogging *self, uint32_t value) { self->SetByte34(value); }
bool CC_THISCALL S4R_CFogging_SectorRowsDone(CFogging *self) { return self->SectorRowsDone(); }
/* 0x51b6c0 (ret 0x10). The owner test and the list link follow the disassembly:
   - bit = (1 << level) >> 1 (the shift count is the low five bits of level), tested against the owner table entry of
     the local player (0x807700 + 4 * g_localPlayer); no match leaves the list as it is.
   - the node is appended at the tail of the circular list at revealList (node.next = head, node.prev = old tail,
     head.prev = node, old tail.next = node). The payload is written after the link (+8, +0xC, +0x10 dwords, +0x14 byte)
     and revealCount grows in both cases where the node was allocated. */
void CFogging::AddRevealRecord(uint32_t value1, uint32_t value2, uint32_t value3, uint32_t level)
{
    const int local = GAME_VAR(int, 0x007D2080);
    const uint32_t owners = GAME_VAR(uint32_t, 0x00807700 + 4 * (uint32_t)local);
    const uint32_t bit = (1u << (level & 31u)) >> 1;
    if ((bit & owners) == 0)
        return;

    FogRevealNode *node = util::NewBytes<FogRevealNode>(sizeof(FogRevealNode));
    if (node == NULL)
        return;

    FogRevealNode *head = revealList;
    if (head == NULL) {
        /* the original dereferences the head; an empty list is made circular here */
        node->next = node;
        node->prev = node;
        revealList = node;
    } else {
        FogRevealNode *tail = head->prev;
        if (tail == NULL)
            tail = node;
        node->next = head;
        node->prev = tail;
        head->prev = node;
        node->prev->next = node;
    }

    node->value1 = value1;
    node->value2 = value2;
    node->value3 = value3;
    node->level  = (uint8_t)level;
    revealCount++;
}

void CC_THISCALL S4R_CFogging_AddRevealRecord(CFogging *self, uint32_t value1, uint32_t value2, uint32_t value3, uint32_t level)
{
    self->AddRevealRecord(value1, value2, value3, level);
}

/* 0x51a6e0 (ret 8). The table is read from memory: count word at 0x66E5D6, entries of four bytes at 0x66E6F0
   (dx, dy, level). Each cell is lowered to the entry's level only when its primary level is higher. */
void CFogging::Spread(int x, int y)
{
    const int count = GAME_VAR(uint16_t, 0x0066E5D6);
    const int W = MAP_WIDTH;
    for (int k = 0; k < count; k++) {
        const uint32_t entry = 0x0066E6F0u + 4u * (uint32_t)k;
        const int dx = GAME_VAR(int8_t, entry);
        const int dy = GAME_VAR(int8_t, entry + 1);
        const uint8_t level = GAME_VAR(uint8_t, entry + 2);
        const int index = (x + dx) + W * (y + dy);
        uint8_t *cell = &cellLevels[index];
        if ((*cell & 7) > level)
            *cell = (uint8_t)((*cell & 0x38) | level);
    }
}

/* 0x51b4c0 (ret 0xC). Cells are addressed as W * y + x (the cellLevels array at +0x0C); the tables are read from memory
   (dx at byte 0, dy at byte 1, level at byte 2 of each entry). */
void CFogging::Stamp(int x, int y, uint32_t level)
{
    const int W = MAP_WIDTH;
    const int local = GAME_VAR(int, 0x007D2080);
    const uint32_t owner = unknownFlag4C != 0
        ? ((1u << (local & 31)) >> 1)
        : GAME_VAR(uint32_t, 0x00807700 + 4u * (uint32_t)local);
    const uint32_t levelBit = (1u << (level & 31u)) >> 1;
    const int centre = W * y + x;

    if ((owner & levelBit) != 0) {
        const uint8_t c = cellLevels[centre];
        if ((c & 7) == 0)
            return;
        cellLevels[centre] = (uint8_t)(c & 0x38);
        Spread(x, y);
        return;
    }

    const uint8_t c = cellLevels[centre];
    if ((c & 7) >= 3)
        return;
    cellLevels[centre] = (uint8_t)((c & 0x38) | 3);

    /* the 19 neighbours of the table at 0x66E6EC (dx at +0, dy at +1 of each four-byte entry) */
    for (uint32_t n = 0; n < 19; n++) {
        const uint32_t entry = 0x0066E6ECu + 4u * n;
        const int nx = x + GAME_VAR(int8_t, entry);
        const int ny = y + GAME_VAR(int8_t, entry + 1);
        const int nIndex = W * ny + nx;
        const uint8_t nb = cellLevels[nIndex];
        if ((nb & 7) == 0)
            continue;

        /* the first entry (0x66E6F0 on) whose cell, offset from the neighbour, has primary 0 gives the level */
        uint32_t newLevel = 3;
        for (uint32_t k = 0; k < 18; k++) {
            const uint32_t e = 0x0066E6F0u + 4u * k;
            const int cx = nx + GAME_VAR(int8_t, e);
            const int cy = ny + GAME_VAR(int8_t, e + 1);
            if ((cellLevels[W * cy + cx] & 7) == 0) {
                newLevel = GAME_VAR(uint8_t, e + 2);
                break;
            }
        }
        cellLevels[nIndex] = (uint8_t)((nb & 0x38) | newLevel);
    }
}

/* 0x51a7d0 (ret 0xC). Table reads as in the disassembly: the entries (dx, dy) are bytes, the counts are words. */
void CFogging::SightRing(int x, int y, uint32_t ring)
{
    const int W = MAP_WIDTH;
    const uint32_t count = GAME_VAR(uint16_t, 0x0066E5BE + 4u * ring);

    /* the clearing pass: count + 1 entries from 0x66E6EC (dx at +0, dy at +1) */
    for (uint32_t k = 0; k <= count; k++) {
        const uint32_t entry = 0x0066E6ECu + 4u * k;
        const int nx = x + GAME_VAR(int8_t, entry);
        const int ny = y + GAME_VAR(int8_t, entry + 1);
        if ((uint32_t)nx < (uint32_t)W && (uint32_t)ny < (uint32_t)W) {
            uint8_t *cell = &cellLevels[W * ny + nx];
            if ((*cell & 0x38) != 0)
                *cell = (uint8_t)(*cell & 0xC7);
        }
    }

    /* the six rings: ring k (k = 1..6) takes the level 8 * k where it is lower than the cell's secondary level */
    uint8_t level = 0;
    for (uint32_t m = ring + 1; m <= ring + 6; m++) {
        level = (uint8_t)(level + 8);
        const uint32_t countM = GAME_VAR(uint16_t, 0x0066E5BE + 4u * m);
        const uint32_t countPrev = GAME_VAR(uint16_t, 0x0066E5BE + 4u * (m - 1));
        if (countPrev > countM)
            continue;
        for (uint32_t j = countPrev; j <= countM; j++) {
            const uint32_t entry = 0x0066E6EDu + 4u * j;
            const int nx = x + GAME_VAR(int8_t, entry - 1);
            const int ny = y + GAME_VAR(int8_t, entry);
            if ((uint32_t)nx < (uint32_t)W && (uint32_t)ny < (uint32_t)W) {
                uint8_t *cell = &cellLevels[W * ny + nx];
                if (level < (*cell & 0x38))
                    *cell = (uint8_t)((*cell & 0xC7) | level);
            }
        }
    }
}

/* 0x51a920 (ret 4). The owner mask is the local player's bit (flag 0x4C set) or the owner table entry (flag clear). */
void CFogging::ObjectSightPass(int arg)
{
    if (arg <= 0)
        objectCursor = 0;

    const int local = GAME_VAR(int, 0x007D2080);
    const uint32_t owner = unknownFlag4C != 0
        ? ((1u << (local & 31)) >> 1)
        : GAME_VAR(uint32_t, 0x00807700 + 4u * (uint32_t)local);

    const uint32_t count = GAME_VAR(uint32_t, 0x00778A50);
    uint32_t limit = ((count + 31u) >> 5) * ((uint32_t)arg + 1u);
    if (limit > count)
        limit = count;

    const uint32_t cursor = (uint32_t)objectCursor;
    if (cursor > limit) {
        objectCursor = (int)(limit + 1);
        return;
    }
    for (uint32_t i = cursor; i <= limit; i++) {
        uint8_t *obj = (uint8_t *)GAME_VAR(uint32_t, 0x00738A4C + 4u * i);
        if (obj != NULL)
            ObjectSight(obj, owner);
    }
    objectCursor = (int)(limit + 1);
}

/* one object of the pass. Type 8 with the word 0x32 or 0x33 is stamped at level 0x19 without the owner and position
   tests (the original jumps past them). Other objects need the owner bit of their nibble at +0x20, flag +0x14 bit
   0x2000000, and a level from their type: 1 (flag +0x14 low nibble set, bit 15 clear; level 0x19 when the word at +0x0C
   is 0x30, else 0x0F), 2 (0x19), 4 (0x14), 8 (the word at +0x0C, minus 0x1F, indexes the kind table at 0x51AB14: kinds
   0 and 1 give 0x14 and 0x2D; kinds 2, 3 and 4 give 0x23, 0x28 and 0x2D, each only when the byte at +0x1D of the
   object at +0x58 is set). Types 3, 5, 6 and 7 do nothing. The stamp needs the position x >= 2 and y >= 2. */
void CFogging::ObjectSight(uint8_t *obj, uint32_t owner)
{
    const uint8_t type = obj[0x0A];
    const uint16_t word = *(uint16_t *)(obj + 0x0C);
    const uint32_t flag14 = *(uint32_t *)(obj + 0x14);
    const uint32_t pos = *(uint32_t *)(obj + 0x18);
    const int posX = (int)(pos & 0xFFFFu);
    const int posY = (int)((int32_t)pos >> 16);

    if (type == 8 && (word == 0x32 || word == 0x33)) {
        if ((flag14 & 0x200000u) == 0)
            return;
        SightRing(posX, posY, 0x19);
        return;
    }

    const uint32_t bit = (1u << (obj[0x20] >> 4)) >> 1;
    if ((owner & bit) == 0)
        return;
    if ((flag14 & 0x2000000u) == 0)
        return;

    uint32_t level;
    switch (type) {
    case 1:
        if ((flag14 & 0x0Fu) == 0 || (flag14 & 0x8000u) != 0)
            return;
        level = (word == 0x30) ? 0x19u : 0x0Fu;
        break;
    case 2:
        level = 0x19;
        break;
    case 4:
        level = 0x14;
        break;
    case 8: {
        const uint32_t index = (uint32_t)word - 0x1Fu;
        if (index > 0x11)
            return;
        const uint8_t kind = GAME_VAR(uint8_t, 0x0051AB14 + index);
        const uint8_t *sub = *(uint8_t **)(obj + 0x58);
        switch (kind) {
        case 0: level = 0x14; break;
        case 1: level = 0x2D; break;
        case 2: if (sub == NULL || sub[0x1D] == 0) return; level = 0x23; break;
        case 3: if (sub == NULL || sub[0x1D] == 0) return; level = 0x28; break;
        case 4: if (sub == NULL || sub[0x1D] == 0) return; level = 0x2D; break;
        default: return;
        }
        break;
    }
    default:
        return;
    }

    if (posX < 2 || posY < 2)
        return;
    SightRing(posX, posY, level);
}

/* 0x51ade0 (ret 0). Blocks are 16 x 16 cells; there are W / 16 blocks per row and column. The block table is at
   0x832828 with 128 bytes per block row and 2 bytes per block. The tile record of a cell's object id has its low nibble
   selecting the owner bit (the same owner as ObjectSightPass). */
void CFogging::ClearSectorLevels()
{
    const int W = MAP_WIDTH;
    uint8_t *levels = cellLevels;
    for (int i = 0; i < W * W; i++)
        levels[i] = 7;

    const int local = GAME_VAR(int, 0x007D2080);
    const uint32_t owner = unknownFlag4C != 0
        ? ((1u << (local & 31)) >> 1)
        : GAME_VAR(uint32_t, 0x00807700 + 4u * (uint32_t)local);
    const int B = W >> 4;
    const uint16_t *objectIds = (const uint16_t *)GAME_VAR(uint32_t, 0x009A4124);

    /* phase 1: the cells of the owner's blocks, whose tile record bit the owner has, lose their level */
    for (int r = 0; r < B; r++) {
        for (int c = 0; c < B; c++) {
            const uint8_t block = GAME_VAR(uint8_t, 0x00832828 + 128u * (uint32_t)r + 2u * (uint32_t)c);
            if ((block & (uint8_t)owner) == 0)
                continue;
            for (int y = 16 * r; y < 16 * r + 16; y++) {
                for (int x = 16 * c; x < 16 * c + 16; x++) {
                    const int idx = W * y + x;
                    const uint32_t id = objectIds[idx];
                    const uint32_t record = GAME_VAR(uint32_t, 0x009040F8 + 20u * id);
                    const uint32_t bit = (1u << (record & 0xFu)) >> 1;
                    if ((owner & bit) != 0)
                        levels[idx] = 0;
                }
            }
        }
    }

    /* phase 2: in the blocks with a nonzero block byte, each cell at level 0 lowers its six neighbours (the offsets at
       0x681E20, set at start-up from the map width) that are above 1 to 1; when one changed, the table entries from
       index 6 (0x66E708 on, while below the count) lower the cells around the cell to their level. The neighbours are
       not bounds checked, as in the original. */
    const int count = GAME_VAR(uint16_t, 0x0066E5D6);
    for (int r = 0; r < B; r++) {
        for (int c = 0; c < B; c++) {
            const uint8_t block = GAME_VAR(uint8_t, 0x00832828 + 128u * (uint32_t)r + 2u * (uint32_t)c);
            if (block == 0)
                continue;
            for (int y = 16 * r; y < 16 * r + 16; y++) {
                for (int x = 16 * c; x < 16 * c + 16; x++) {
                    const int idx = W * y + x;
                    if (levels[idx] != 0)
                        continue;
                    bool changed = false;
                    for (uint32_t k = 0; k < 6; k++) {
                        const int32_t offset = GAME_VAR(int32_t, 0x00681E20 + 4u * k);
                        uint8_t *nb = &levels[idx + offset];
                        if (*nb > 1) {
                            *nb = 1;
                            changed = true;
                        }
                    }
                    if (changed && count >= 7) {
                        for (uint32_t k = 6; k < (uint32_t)count; k++) {
                            const uint32_t entry = 0x0066E6F0u + 4u * k;
                            const int nx = x + GAME_VAR(int8_t, entry);
                            const int ny = y + GAME_VAR(int8_t, entry + 1);
                            const uint8_t level = GAME_VAR(uint8_t, entry + 2);
                            uint8_t *cell = &levels[W * ny + nx];
                            if (*cell > level)
                                *cell = level;
                        }
                    }
                }
            }
        }
    }
}

/* 0x51a760 (ret 8) */
void CFogging::CopyLevelRows(int start, int end)
{
    const int W = MAP_WIDTH;
    for (int i = start * W; i < end * W; i++) {
        const uint8_t level = cellLevels[i];
        cellLevels[i] = (uint8_t)((level & 7) | ((level << 3) & 0xFF));
    }
}

/* 0x51acd0 (ret 0) */
void CFogging::CopyLevelsToGrid()
{
    const int W = MAP_WIDTH;
    const int n = W * W;
    for (int i = 0; i < n; i++) {
        const uint8_t orig = cellLevels[i];
        cellLevels[i] = (uint8_t)((orig & 7) | ((orig << 3) & 0xFF));
        uint8_t state = cells[i].state & 0xC0;
        state = (uint8_t)(state | ((orig >> 3) & 7) | (orig & 0x38));
        cells[i].state = state;
    }
}

/* 0x51b080 (vfunc 0x10, ret 0) */
void CFogging::Update()
{
    const int W = MAP_WIDTH;
    ClearSectorLevels();
    CopyLevelRows(0, W);
    for (int k = 0; k < 32; k++)
        ObjectSightPass(k);
    if (unknownFlag04 == 0) {
        CopyLevelsToGrid();
        unknownFlag04 = 0;
    }

    const int fade = GAME_VAR(int, 0x00A32A08);
    if (fade != 0)
        ((void(CC_STDCALL *)(int, int))GAME_VAR(uint32_t, 0x005C11C4))(fade, 0);

    ruleMode = FogRuleSwitchOnCounter;
    unknown14 = 0;
    switchCounter = 0;
    StoreHeapBlock28Key(0);

    if (heapBlock28 != NULL && heapBlock2C != NULL) {
        uint32_t *src = (uint32_t *)heapBlock28;
        uint32_t *dst = (uint32_t *)heapBlock2C;
        dst[0] = src[0] ^ 0x90909090u;
        dst[1] = src[1] + 0x0A0A0A0Au;
    }

    unknown30 = 0;
    SetByte34(0);
}

void CC_THISCALL S4R_CFogging_ClearSectorLevels(CFogging *self) { self->ClearSectorLevels(); }
void CC_THISCALL S4R_CFogging_CopyLevelRows(CFogging *self, int start, int end) { self->CopyLevelRows(start, end); }
void CC_THISCALL S4R_CFogging_CopyLevelsToGrid(CFogging *self) { self->CopyLevelsToGrid(); }
void CC_THISCALL S4R_CFogging_Update(CFogging *self) { self->Update(); }

void CC_THISCALL S4R_CFogging_ObjectSightPass(CFogging *self, int arg) { self->ObjectSightPass(arg); }
void CC_THISCALL S4R_CFogging_SightRing(CFogging *self, int x, int y, uint32_t ring) { self->SightRing(x, y, ring); }
void CC_THISCALL S4R_CFogging_Spread(CFogging *self, int x, int y) { self->Spread(x, y); }
void CC_THISCALL S4R_CFogging_Stamp(CFogging *self, int x, int y, uint32_t level) { self->Stamp(x, y, level); }

void CC_THISCALL S4R_CFogging_Reset(CFogging *self) { self->Reset(); }
void CC_THISCALL S4R_CFogging_FillLevels(CFogging *self, int arg) { self->FillLevels(arg); }
bool CC_THISCALL S4R_CFogging_IsCellVisible(CFogging *self, int x, int y) { return self->IsCellVisible(x, y); }
