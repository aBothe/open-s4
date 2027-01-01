/**
 * @file CFogging.cpp
 * @brief -
 * @details
 *   the rebuilt methods of CFogging (CFogging.hpp): the reset, and the cell visibility test that the view and the
 *   sound manager call (the virtual slot 8 = byte offset 0x20 of the object).
 */

/* CFogging.cpp - the rebuilt methods of CFogging (CFogging.hpp) */
#include "game/cheats/PlayerManacopters.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/CGameClock.hpp"
#include "game/CPlayerManager.hpp"
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CFogging.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "util/GameHeap.hpp"
#include "game/map/FogRule.hpp"
#include "game/map/FogCell.hpp"
#include "game/map/FogRevealNode.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "engine/IGfxEngine.hpp"
#include "engine/CellKind.hpp"
#include "io/stream/CMemStream.hpp"

using game::simulation::SettlerKind;

using game::BuildingKind;

using game::simulation::ObjectFlags;
using game::simulation::ObjectKind;

using game::simulation::CObjectList;
using game::map::CFogging;
using game::map::FogCell;
using game::map::FogRule;


/* the game's free (cdecl, one argument), see CAIAgent.cpp */
static void GameFree(void *p)
{
    msvc6::OperatorDelete(p);
}

namespace {

/* the sight kind per building from Shipyard on (0x51AB14, a table inside the code of the original) */
constexpr uint8_t kBuildingSightKinds[18] = {
    0, 0, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 1, 2,
    3, 4,
};

} /* namespace */

/* the kind table of the building sight (one byte per building index, 0x51AB14; the owner is not known) */
static uint8_t BuildingSightKind(uint32_t index)
{
    return kBuildingSightKinds[index];
}

/* 0x51ad90 (ret 0): clears the state; the grid and the rule go to zero, the two heap blocks are freed */
void CFogging::Reset()
{
    keepLoadedGrid = 0;
    cells         = NULL;
    cellLevels    = NULL;
    ruleMode      = FogRuleNone;
    sliceStep     = 0;
    if (heapBlock28 != NULL) {
        GameFree(heapBlock28);
        heapBlock28 = NULL;
    }
    if (heapBlock2C != NULL) {
        GameFree(heapBlock2C);
        heapBlock2C = NULL;
    }
    alliesDontRevealFog = 0;
    alliesDontRevealFogRequested = 0;
    alliesSettingChanged = 0;
}

/* 0x51b630 (ret 8): the cell (x, y) is visible when the level picked by the rule is below 3. The state byte of the
   cell has two 3-bit levels: previousLevel (bits 0-2) and currentLevel (bits 3-5). The rule picks the current one
   with FogRuleSwitchOnCounter (switchCounter >= 15) or FogRuleSwitchOnRow (y > lastChangedRow). The other rules, and
   FogRuleNone with a grid, see every cell. No grid: nothing is visible. */
bool CFogging::IsCellVisible(int x, int y)
{
    const int W = (::game::map::Landscape::Get().Size());
    if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)W)
        return false;
    if (cells == NULL)
        return false;

    const FogCell &cell = cells[W * y + x];
    const unsigned previousLevel   = cell.state & 7u;
    const unsigned currentLevel = (cell.state >> 3) & 7u;

    unsigned level;
    switch (ruleMode) {
    case FogRuleSwitchOnCounter:
        level = ((unsigned)switchCounter >= 15u) ? currentLevel : previousLevel;
        break;
    case FogRuleSwitchOnRow:
        level = (y > lastChangedRow) ? currentLevel : previousLevel;
        break;
    default:
        return true;
    }
    return level < 3u;
}

/* 0x51ad30 (ret 8): Reset, then the grid and the levels are attached (cells, cellLevels). Each of the two heap blocks
   (eight bytes) is allocated when it is missing, and the first two dwords of both blocks are cleared. */
void CFogging::AttachGrid(FogCell *grid, uint8_t *levels)
{
    Reset();
    cells      = grid;
    cellLevels = levels;
    if (heapBlock28 == NULL)
        heapBlock28 = util::NewBytes<uint8_t>(8);
    if (heapBlock2C == NULL)
        heapBlock2C = util::NewBytes<uint8_t>(8);
    static_cast<uint32_t *>(heapBlock28)[0] = 0;
    static_cast<uint32_t *>(heapBlock28)[1] = 0;
    static_cast<uint32_t *>(heapBlock2C)[0] = 0;
    static_cast<uint32_t *>(heapBlock2C)[1] = 0;
}

/* the first check of a heap block of the mode switch (0x51b130): the first dword, xor 0x90909090, is the key of the map
   width and the global at 0x8076c8. The second check of the original only compares a 0/1 flag with 1, so it always
   passes and is not repeated here. */
static bool HeapBlockKeyOk(const void *block)
{
    const uint32_t *d = static_cast<const uint32_t *>(block);
    const uint32_t W        = (uint32_t)(::game::map::Landscape::Get().Size());
    const uint32_t base     = CFogging::HeapBlockBase();
    const uint32_t expected = ((((W << 4) + base) << 4)) + 0x9745935u;
    return (d[0] ^ 0x90909090u) == expected;
}

/* 0x51a6a0 (ret 0x10): slice number index of the map rows cut into count slices of width / count rows; the end is the
   width when the slice would go past it. */
static void SliceRows(int index, int count, int *start, int *end)
{
    const int W    = (::game::map::Landscape::Get().Size());
    const int size = (int)((unsigned)W / (unsigned)count);
    const int s    = size * index;
    const int e    = s + size;
    *start = s;
    *end   = e > W ? W : e;
}

/* 0x51b130 (vfunc 0x14, ret 0) */
void CFogging::SwitchMode()
{
    if (ruleMode == FogRuleSwitchOnCounter)
        SwitchCounterStep();
    else if (ruleMode == FogRuleSwitchOnRow)
        SwitchRowStep();
}

/* the row rule (ruleMode 2) of 0x51b130 */
void CFogging::SwitchRowStep()
{
    const bool heapOk = heapBlock2C != NULL && HeapBlockKeyOk(heapBlock2C);
    if (!heapOk || heapCheckRuns == 1 || heapCheckRuns == 2) {
        int start = 0, end = 0;
        SliceRows(sliceStep, 8, &start, &end);
        RefreshRows(start, end);
        engine::IGfxEngine *gfx = engine::IGfxEngine::Current();
        if (gfx != nullptr)
            gfx->SetFoggingUpdateMode(end);
    }

    if (++sliceStep < 8)
        return;
    if (alliesSettingChanged != 0) {
        alliesDontRevealFog = alliesDontRevealFogRequested;
        alliesSettingChanged = 0;
        ClearSectorLevels();
        CopyLevelRows(0, (::game::map::Landscape::Get().Size()));
    }
    CheckLandExplored();
    if (engine::IGfxEngine *gfx = engine::IGfxEngine::Current(); gfx != nullptr) {
        if (lastChangedRow < 0)
            gfx->SetFoggingRange(0, -1);
        else
            gfx->SetFoggingRange(firstChangedRow, lastChangedRow);
    }

    ruleMode      = FogRuleSwitchOnCounter;
    sliceStep     = 0;
    switchCounter = 0;
    if (heapBlock28 != NULL && heapBlock2C != NULL) {
        uint32_t *src = (uint32_t *)heapBlock28;
        uint32_t *dst = (uint32_t *)heapBlock2C;
        dst[0] = src[0] ^ 0x90909090u;
        dst[1] = src[1] + 0x0A0A0A0Au;
    }
    if (heapBlock2C != NULL && HeapBlockKeyOk(heapBlock2C))
        heapCheckRuns++;
    else
        heapCheckRuns = 0;
}

/* the counter rule (ruleMode 1) of 0x51b130 */
void CFogging::SwitchCounterStep()
{
    const bool heapOk = heapBlock2C != NULL && HeapBlockKeyOk(heapBlock2C);
    const bool counts = !(heapOk && heapCheckRuns != 1 && heapCheckRuns != 2);
    if (counts && switchCounter < 15) {
        switchCounter++;
        if (engine::IGfxEngine *gfx = engine::IGfxEngine::Current(); gfx != nullptr)
            gfx->SetFoggingFadingStep(switchCounter);
    }
    if (heapOk) {
        if (heapCheckRuns == 1 || heapCheckRuns == 2) {
            int start = 0, end = 0;
            SliceRows(sliceStep, 32, &start, &end);
            ClearSecondaryRows(start, end);
        }
    } else {
        ObjectSightPass(sliceStep);
    }

    if (++sliceStep >= 0x20) {
        ruleMode      = FogRuleSwitchOnRow;
        sliceStep     = 0;
        firstChangedRow = 0x4000;
        lastChangedRow     = -1;
    }

    /* the reveal records: each gives its sight ring, and the first is removed once its tick has come */
    if (revealCount == 0)
        return;
    FogRevealNode *head = revealList;
    for (FogRevealNode *n = head->next; n != head; n = n->next)
        SightRing((int)n->x, (int)n->y, 0x23);
    FogRevealNode *first = head->next;
    const uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    if (first->untilTick > tick)
        return;
    first->prev->next = first->next;
    first->next->prev = first->prev;
    GameFree(first);
    revealCount--;
}

/* 0x51a470 (ret 0) */
void CFogging::CheckLandExplored()
{
    if (landExploredCheckEnabled == 0)
        return;
    const int B = (::game::map::Landscape::Get().Size()) >> 4;
    while (exploredCheckRow < B) {
        if (!IsSectorExplored((int)exploredCheckColumn, exploredCheckRow))
            return;
        exploredCheckColumn++;
        if ((int)exploredCheckColumn >= B) {
            exploredCheckColumn = 0;
            exploredCheckRow++;
        }
    }
}

/* 0x51a4c0 (ret 8) */
bool CFogging::IsSectorExplored(int col, int row)
{
    const int W = (::game::map::Landscape::Get().Size());
    const int B = W >> 4;
    const int dA = (col + 1 < B - col) ? col + 1 : B - col;
    const int dB = (row + 1 < B - row) ? row + 1 : B - row;
    const int radius = dA < dB ? dA : dB;
    if (radius <= 2)
        return true;
    const int T = (0xB - radius) * 16;
    const int limit = T > 0x50 ? 0x50 : T;

    const uint8_t *flags     = game::map::Landscape::Get().CellFlags(); /* bit 0 of a cell's flag byte */
    int count = 0;
    for (int y = row * 16; y < row * 16 + 16; y++) {
        for (int x = col * 16; x < col * 16 + 16; x++) {
            const int idx = W * y + x;
            const bool grass = engine::IsInGroup(game::map::Landscape::Get().KindAt(idx), engine::CellKind::Grass);
            if (!grass && (flags[idx] & 1) != 0)
                continue;
            if ((cells[idx].state & 0x38) <= 0x18)
                continue;
            if (++count >= limit)
                return false;
        }
    }
    return true;
}

/* 0x51a7a0 (ret 8) */
void CFogging::ClearSecondaryRows(int startRow, int endRow)
{
    const int W = (::game::map::Landscape::Get().Size());
    for (int i = startRow * W; i < endRow * W; i++)
        cellLevels[i] &= 0xC7;
}

/* 0x51ab30 (ret 8). The original is MMX code on eight-byte groups; this is the same per-byte logic. */
void CFogging::RefreshRows(int startRow, int endRow)
{
    const int W = (::game::map::Landscape::Get().Size());
    const int groups = W >> 3;
    int minRow  = firstChangedRow;
    int lastRow = lastChangedRow;
    for (int y = startRow; y < endRow; y++) {
        bool rowEqual = true;
        uint8_t *lv = cellLevels + W * y;
        FogCell *gr = cells + W * y;
        for (int g = 0; g < groups; g++) {
            uint8_t lvl[8], secLevel[8];
            bool allF = true;
            for (int k = 0; k < 8; k++) {
                const uint8_t L = lv[8 * g + k];
                const uint8_t P = L & 7u;
                const uint8_t S = L & 0x38u;
                secLevel[k] = S;
                const bool equal = ((P << 3) & 0xFFu) == S;
                uint8_t T = 0;
                if (equal) {
                    const unsigned sum = L + 0x40u;
                    T = (uint8_t)((sum > 0xFFu ? 0xFFu : sum) & 0xC0u);
                }
                if (T != 0xC0)
                    allF = false;
                lvl[k] = (uint8_t)(T | P | (P << 3));
            }
            for (int k = 0; k < 8; k++)
                lv[8 * g + k] = lvl[k];
            if (allF)
                continue;
            for (int k = 0; k < 8; k++) {
                FogCell &cell = gr[8 * g + k];
                const uint8_t G    = cell.state;
                const uint8_t Gsec = G & 0x38u;
                const uint8_t Gkp  = G & 0xC0u;
                const uint8_t X    = (Gsec == 0x38u) ? 0x38u : 0x18u;
                const uint8_t M    = Gsec > X ? Gsec : X;
                const uint8_t mn   = secLevel[k] < M ? secLevel[k] : M;
                const uint8_t next = (uint8_t)(mn | Gkp | (Gsec >> 3));
                if (next == G)
                    continue;
                /* not in the original, which reports a row only when a new level differs and flags no cell: its partial
                   ground draw then leaves triangles with the shade of an earlier level (see docs/rebuild-differences.md) */
                rowEqual = false;
                cell.state = (uint8_t)(next | FogCell::kRedraw);
            }
        }
        if (!rowEqual) {
            if (y < minRow)
                minRow = y;
            lastRow = y;
        }
    }
    firstChangedRow = minRow;
    lastChangedRow       = lastRow;
}

/* 0x51a650 (ret 4): the level of every cell: 7 for a zero argument, else 0; the state's bits 6-7 are kept */
void CFogging::FillLevels(int arg)
{
    const int n = (::game::map::Landscape::Get().Size()) * (::game::map::Landscape::Get().Size());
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
uint32_t CFogging::GridPreviousLevel(int index)
{
    if (cells == NULL)
        return 0;
    return cells[index].state & 7u;
}

/* 0x51a360 (ret 4): no grid gives 0 */
uint32_t CFogging::GridCurrentLevel(int index)
{
    if (cells == NULL)
        return 0;
    return (cells[index].state >> 3) & 7u;
}

/* 0x51a380 (ret 0) */
bool CFogging::IsLifted()
{
    if (heapBlock28 == NULL)
        return false;
    return (*(uint8_t *)heapBlock28 & 1u) != 0;
}

/* 0x51a3a0 (ret 4): the first dword of the block is ((width << 4) + base) << 4 + (seed & 0xFF) * 0x9745935, where
   base is the dword at 0x8076c8 and seed is 0 or 1 (FogLift); the second dword is ((first >> 2) + 0x3954857) ^ 0x865f5f29. No block: nothing. */
void CFogging::SetLifted(FogLift lift)
{
    if (heapBlock28 == NULL)
        return;
    const uint32_t width = (uint32_t)(::game::map::Landscape::Get().Size());
    const uint32_t base  = CFogging::HeapBlockBase();
    uint32_t first = ((width << 4) + base) << 4;
    first += static_cast<uint32_t>(lift) * 0x9745935u;
    uint32_t *block = (uint32_t *)heapBlock28;
    block[0] = first;
    block[1] = ((first >> 2) + 0x3954857u) ^ 0x865F5F29u;
}

/* 0x51a3f0 (ret 4): alliesSettingChanged is set when alliesDontRevealFogRequested changes */
void CFogging::SetAlliesDontRevealFog(uint32_t value)
{
    const uint8_t v = (uint8_t)value;
    if (alliesDontRevealFogRequested != v) {
        alliesDontRevealFogRequested = v;
        alliesSettingChanged = 1;
    }
}

/* 0x51a410 (ret 0): alliesDontRevealFog takes alliesDontRevealFogRequested; keepLoadedGrid and alliesSettingChanged are cleared; then the update (vfunc 4) runs as a tail call */
void CFogging::ResetFogging()
{
    keepLoadedGrid = 0;
    alliesSettingChanged = 0;
    alliesDontRevealFog = alliesDontRevealFogRequested;
    Update();
}

/* 0x51a430 (ret 4) */
void CFogging::EnableLandExploredCheck(uint32_t value)
{
    landExploredCheckEnabled      = (uint8_t)value;
    exploredCheckColumn = 0;
    exploredCheckRow = 0;
}

/* 0x51a450 (ret 0): signed compare of the sector row with the width / 16 */
bool CFogging::IsLandExplored()
{
    const int rows = (::game::map::Landscape::Get().Size()) >> 4;
    return exploredCheckRow >= rows;
}

uint32_t CC_THISCALL S4R_CFogging_CellLevelsPrimary(CFogging *self, int index) { auto result = self->CFogging::CellLevelsPrimary(index); S4R_NO_TAIL_JUMP(); return result; }
uint32_t CC_THISCALL S4R_CFogging_CellLevelsSecondary(CFogging *self, int index) { auto result = self->CFogging::CellLevelsSecondary(index); S4R_NO_TAIL_JUMP(); return result; }
uint32_t CC_THISCALL S4R_CFogging_GridPreviousLevel(CFogging *self, int index) { auto result = self->CFogging::GridPreviousLevel(index); S4R_NO_TAIL_JUMP(); return result; }
uint32_t CC_THISCALL S4R_CFogging_GridCurrentLevel(CFogging *self, int index) { auto result = self->CFogging::GridCurrentLevel(index); S4R_NO_TAIL_JUMP(); return result; }
bool CC_THISCALL S4R_CFogging_IsLifted(CFogging *self) { auto result = self->CFogging::IsLifted(); S4R_NO_TAIL_JUMP(); return result; }
void CC_THISCALL S4R_CFogging_SetLifted(CFogging *self, uint32_t lift) { self->CFogging::SetLifted(static_cast<game::map::CFogging::FogLift>(lift)); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_SetAlliesDontRevealFog(CFogging *self, uint32_t value) { self->CFogging::SetAlliesDontRevealFog(value); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_ResetFogging(CFogging *self) { self->CFogging::ResetFogging(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_EnableLandExploredCheck(CFogging *self, uint32_t value) { self->CFogging::EnableLandExploredCheck(value); S4R_NO_TAIL_JUMP(); }
bool CC_THISCALL S4R_CFogging_IsLandExplored(CFogging *self) { auto result = self->CFogging::IsLandExplored(); S4R_NO_TAIL_JUMP(); return result; }
/* 0x51b6c0 (ret 0x10). The owner test and the list link follow the disassembly:
   - bit = (1 << level) >> 1 (the shift count is the low five bits of level), tested against the owner table entry of
     the local player (0x807700 + 4 * g_localPlayer); no match leaves the list as it is.
   - the node is appended at the tail of the circular list at revealList (node.next = head, node.prev = old tail,
     head.prev = node, old tail.next = node). The payload is written after the link (+8, +0xC, +0x10 dwords, +0x14 byte)
     and revealCount grows in both cases where the node was allocated. */
void CFogging::AddRevealRecord(uint32_t x, uint32_t y, uint32_t untilTick, uint32_t level)
{
    const int local = ::game::CPlayerManager::LocalPlayer();
    const uint32_t owners = game::ai::AIMaskTables::PlayerMasks()[static_cast<uint32_t>(local)];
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

    node->x         = x;
    node->y         = y;
    node->untilTick = untilTick;
    node->level     = (uint8_t)level;
    revealCount++;
}

void CC_THISCALL S4R_CFogging_AddRevealRecord(CFogging *self, uint32_t x, uint32_t y, uint32_t untilTick, uint32_t level)
{
    self->CFogging::AddRevealRecord(x, y, untilTick, level);
    S4R_NO_TAIL_JUMP();
}

/* the save stream (io::stream::CMemStream): its members dispatch through the stream's vtable slots */
#define STREAM_READ(s, dst, n)        (reinterpret_cast<io::stream::CMemStream *>(s)->Read((dst), (n)))
#define STREAM_READ_INDEX(s, lo, hi)  (reinterpret_cast<io::stream::CMemStream *>(s)->ReadIndex((lo), (hi)))
#define STREAM_EXPECT(s, v)           (reinterpret_cast<io::stream::CMemStream *>(s)->ReadDwordExpect((v)))
#define STREAM_WRITE_BYTES(s, p, n)   (reinterpret_cast<io::stream::CMemStream *>(s)->WriteBytes((p), (n)))
#define STREAM_WRITE_DWORD_5(s, v)    (reinterpret_cast<io::stream::CMemStream *>(s)->WriteDword((v)))
#define STREAM_WRITE_DWORD_6(s, v)    (reinterpret_cast<io::stream::CMemStream *>(s)->WriteTag((v)))

/* 0x51b750 (vfunc 0, stdcall: this, stream). The order of the reads is the original's: the grid bytes first, then the
   list is emptied, the flags are cleared, the tag (0x6eabcb05..07), the records for tags 6 and 7, the flags for tag 7
   and the end dword 0x6eabcbff for tag 7. */
void CC_STDCALL CFogging::ReadState(void *stream)
{
    const uint32_t n = (uint32_t)((::game::map::Landscape::Get().Size()) * (::game::map::Landscape::Get().Size()));
    uint8_t *buf = util::NewBytes<uint8_t>(n);
    STREAM_READ(stream, buf, n);
    for (uint32_t i = 0; i < n; i++)
        cells[i].state |= buf[i];
    GameFree(buf);

    FogRevealNode *head = revealList;
    if (head != NULL) {
        FogRevealNode *node = head->next;
        while (node != head) {
            FogRevealNode *next = node->next;
            node->prev->next = node->next;
            node->next->prev = node->prev;
            GameFree(node);
            revealCount--;
            node = next;
        }
    }

    alliesDontRevealFog = 0;
    alliesDontRevealFogRequested = 0;
    alliesSettingChanged = 0;

    const uint32_t tag = STREAM_READ_INDEX(stream, 0x6EABCB05u, 0x6EABCB07u);
    if (tag >= 0x6EABCB06u) {
        uint32_t count = 0;
        STREAM_READ(stream, &count, 4);
        for (uint32_t i = 0; i < count; i++) {
            uint32_t rec[4];
            STREAM_READ(stream, rec, 0x10);
            FogRevealNode *node = util::NewBytes<FogRevealNode>(sizeof(FogRevealNode));
            if (node != NULL) {
                if (revealList == NULL) {
                    node->next = node;
                    node->prev = node;
                    revealList = node;
                } else {
                    FogRevealNode *h = revealList;
                    FogRevealNode *tail = h->prev;
                    if (tail == NULL)
                        tail = node;
                    node->next = h;
                    node->prev = tail;
                    h->prev = node;
                    node->prev->next = node;
                }
                node->x         = rec[0];
                node->y         = rec[1];
                node->untilTick = rec[2];
                node->level     = (uint8_t)rec[3];
            }
            revealCount++;
        }
    }
    if (tag >= 0x6EABCB07u) {
        const uint32_t flag = STREAM_READ_INDEX(stream, 0, 1);
        alliesDontRevealFog = flag != 0;
        alliesDontRevealFogRequested = flag != 0;
        alliesSettingChanged = 0;
        STREAM_EXPECT(stream, 0x6EABCBFFu);
    }
    keepLoadedGrid = 1;
}

/* 0x51b8d0 (vfunc 4, stdcall: this, stream): the mirror of ReadState. The original's record is 16 bytes: three dwords,
   then the level as one byte; the other three bytes of that dword were the stack's (unset) bytes, and are written as 0. */
void CC_STDCALL CFogging::WriteState(void *stream)
{
    const uint32_t n = (uint32_t)((::game::map::Landscape::Get().Size()) * (::game::map::Landscape::Get().Size()));
    uint8_t *buf = util::NewBytes<uint8_t>(n);
    for (uint32_t i = 0; i < n; i++)
        buf[i] = (uint8_t)(cells[i].state & 0x3F);
    STREAM_WRITE_BYTES(stream, buf, n);
    GameFree(buf);

    STREAM_WRITE_DWORD_6(stream, 0x6EABCB07u);
    STREAM_WRITE_DWORD_5(stream, revealCount);
    FogRevealNode *head = revealList;
    if (head != NULL) {
        for (FogRevealNode *node = head->next; node != head; node = node->next) {
            uint32_t rec[4];
            rec[0] = node->x;
            rec[1] = node->y;
            rec[2] = node->untilTick;
            rec[3] = node->level;
            STREAM_WRITE_BYTES(stream, rec, 0x10);
        }
    }
    STREAM_WRITE_DWORD_5(stream, (uint32_t)alliesDontRevealFogRequested);
    STREAM_WRITE_DWORD_6(stream, 0x6EABCBFFu);
}

void CC_STDCALL S4R_CFogging_ReadState(CFogging *self, void *stream) { self->CFogging::ReadState(stream); S4R_NO_TAIL_JUMP(); }
void CC_STDCALL S4R_CFogging_WriteState(CFogging *self, void *stream) { self->CFogging::WriteState(stream); S4R_NO_TAIL_JUMP(); }

/* 0x51a2a0 (thiscall, no arguments, returns this): the constructor. The original stores the high byte of the object's
   address at +0x40 (0 for the static object at 0x81fe48). Placement new at the storage; the vptr is the compiler's. */
CFogging *CFogging::Construct(void *storage)
{
    return new (storage) CFogging();
}

CFogging::CFogging()
{
    byte40 = 0; /* the original stores the high byte of this: 0 for its static object */

    FogRevealNode *head = util::NewBytes<FogRevealNode>(sizeof(FogRevealNode));
    head->next = head;
    head->prev = head;
    revealList = head;
    revealCount = 0;

    keepLoadedGrid = 0;
    cells         = NULL;
    cellLevels    = NULL;
    ruleMode      = FogRuleNone;
    sliceStep     = 0;
    objectCursor  = 0;
    switchCounter = 0;
    firstChangedRow = 0;
    lastChangedRow     = 0;
    heapBlock28   = NULL;
    heapBlock2C   = NULL;
    heapCheckRuns = 0;
    landExploredCheckEnabled        = 0;
    exploredCheckColumn   = 0;
    exploredCheckRow   = 0;
    alliesDontRevealFog = 0;
    alliesDontRevealFogRequested = 0;
    alliesSettingChanged = 0;

}

/* 0x51a250 (thiscall, ret 0): the destructor (non-virtual: the vtable has no destructor slot). Each record is unlinked and freed, then the list head. */
CFogging::~CFogging()
{
    FogRevealNode *head = revealList;
    if (head != NULL) {
        FogRevealNode *node = head->next;
        while (node != head) {
            FogRevealNode *next = node->next;
            node->prev->next = node->next;
            node->next->prev = node->prev;
            GameFree(node);
            revealCount--;
            node = next;
        }
        GameFree(head);
    }
    revealList = NULL;
    revealCount = 0;
}

void CC_STDCALL S4R_CFogging_SliceRows(int index, int count, int *start, int *end) { SliceRows(index, count, start, end); }
CFogging *CC_THISCALL S4R_CFogging_ctor(CFogging *self) { return CFogging::Construct(self); }
void CC_THISCALL S4R_CFogging_Destruct(CFogging *self) { self->~CFogging(); }

/* 0x51a6e0 (ret 8). The table is read from memory: count word at 0x66E5D6, entries of four bytes at 0x66E6F0
   (dx, dy, level). Each cell is lowered to the entry's level only when its primary level is higher. */
void CFogging::Spread(int x, int y)
{
    const int count = SpreadCount();
    const int W = (::game::map::Landscape::Get().Size());
    for (int k = 0; k < count; k++) {
        const int8_t *entry = game::movement::WalkTables::Spiral() + 4 * (k + 1);
        const int dx = entry[0];
        const int dy = entry[1];
        const uint8_t level = static_cast<uint8_t>(entry[2]);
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
    const int W = (::game::map::Landscape::Get().Size());
    const int local = ::game::CPlayerManager::LocalPlayer();
    const uint32_t owner = alliesDontRevealFog != 0
        ? ((1u << (local & 31)) >> 1)
        : game::ai::AIMaskTables::PlayerMasks()[static_cast<uint32_t>(local)];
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
        const int8_t *const step = game::movement::WalkTables::Spiral() + 4 * n;
        const int nx = x + step[0];
        const int ny = y + step[1];
        const int nIndex = W * ny + nx;
        const uint8_t nb = cellLevels[nIndex];
        if ((nb & 7) == 0)
            continue;

        /* the first entry (0x66E6F0 on) whose cell, offset from the neighbour, has primary 0 gives the level */
        uint32_t newLevel = 3;
        for (uint32_t k = 0; k < 18; k++) {
            const int8_t *e = game::movement::WalkTables::Spiral() + 4 * (k + 1);
            const int cx = nx + e[0];
            const int cy = ny + e[1];
            if ((cellLevels[W * cy + cx] & 7) == 0) {
                newLevel = static_cast<uint8_t>(e[2]);
                break;
            }
        }
        cellLevels[nIndex] = (uint8_t)((nb & 0x38) | newLevel);
    }
}

/* 0x51a7d0 (ret 0xC). Table reads as in the disassembly: the entries (dx, dy) are bytes, the counts are words. */
void CFogging::SightRing(int x, int y, uint32_t ring)
{
    const int W = (::game::map::Landscape::Get().Size());
    const uint32_t count = SightRingCount(ring);

    /* the clearing pass: count + 1 entries from 0x66E6EC (dx at +0, dy at +1) */
    for (uint32_t k = 0; k <= count; k++) {
        const int8_t *const step = game::movement::WalkTables::Spiral() + 4 * k;
        const int nx = x + step[0];
        const int ny = y + step[1];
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
        const uint32_t countM = SightRingCount(m);
        const uint32_t countPrev = SightRingCount(m - 1);
        if (countPrev > countM)
            continue;
        for (uint32_t j = countPrev; j <= countM; j++) {
            const int8_t *const step = game::movement::WalkTables::Spiral() + 4 * j;
            const int nx = x + step[0];
            const int ny = y + step[1];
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

    const int local = ::game::CPlayerManager::LocalPlayer();
    const uint32_t owner = alliesDontRevealFog != 0
        ? ((1u << (local & 31)) >> 1)
        : game::ai::AIMaskTables::PlayerMasks()[static_cast<uint32_t>(local)];

    const uint32_t count = static_cast<uint32_t>(CObjectList::LastId());
    uint32_t limit = ((count + 31u) >> 5) * ((uint32_t)arg + 1u);
    if (limit > count)
        limit = count;

    const uint32_t cursor = (uint32_t)objectCursor;
    if (cursor > limit) {
        objectCursor = (int)(limit + 1);
        return;
    }
    for (const int id : CObjectList::Instance().OccupiedIds(static_cast<int>(cursor), static_cast<int>(limit)))
        ObjectSight(CObjectList::Instance()[id], owner);
    objectCursor = (int)(limit + 1);
}

/* one object of the pass. Type 8 with the word 0x32 or 0x33 is stamped at level 0x19 without the owner and position
   tests (the original jumps past them). Other objects need the owner bit of their nibble at +0x20, flag +0x14 bit
   0x2000000, and a level from their type: 1 (flag +0x14 low nibble set, bit 15 clear; level 0x19 when the word at +0x0C
   is 0x30, else 0x0F), 2 (0x19), 4 (0x14), 8 (the word at +0x0C, minus 0x1F, indexes the kind table at 0x51AB14: kinds
   0 and 1 give 0x14 and 0x2D; kinds 2, 3 and 4 give 0x23, 0x28 and 0x2D, each only when hasTarget of the
   object at +0x58 is set). Types 3, 5, 6 and 7 do nothing. The stamp needs the position x >= 2 and y >= 2. */
void CFogging::ObjectSight(game::simulation::ObjectBase *obj, uint32_t owner)
{
    const ObjectKind type = obj->kind;
    const uint16_t word = obj->type;
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(obj->pos));
    const game::map::MapPosition at((int)pos);
    const int posX = at.X();
    const int posY = at.Y();

    if (type == ObjectKind::Building && (word == static_cast<uint16_t>(BuildingKind::Darktemple) ||
                                         word == static_cast<uint16_t>(BuildingKind::Fortress))) {
        if (obj->HasNoFlag(ObjectFlags::Bit21))
            return;
        SightRing(posX, posY, 0x19);
        return;
    }

    const uint32_t bit = (1u << obj->Player()) >> 1;
    if ((owner & bit) == 0)
        return;
#if S4R_PLAYER_MANACOPTERS
    /* not in the original: the player's manacopter sees what it flies over */
    if (game::cheats::PlayerManacopters::IsPlayerManacopter(*obj)) {
        if (posX >= 2 && posY >= 2)
            SightRing(posX, posY, game::cheats::PlayerManacopters::kSightLevel);
        return;
    }
#endif
    if (obj->HasNoFlag(ObjectFlags::Bit25))
        return;

    uint32_t level;
    switch (type) {
    case ObjectKind::Settler:
        if (obj->FlagClass() == game::simulation::ObjectClass::Civilian || obj->HasFlag(ObjectFlags::Held))
            return;
        level = (word == static_cast<uint16_t>(SettlerKind::Thief)) ? 0x19u : 0x0Fu;
        break;
    case ObjectKind::Vehicle:
        level = 0x19;
        break;
    case ObjectKind::VehicleAlt:
        level = 0x14;
        break;
    case ObjectKind::Building: {
        const uint32_t index = (uint32_t)word - static_cast<uint32_t>(BuildingKind::Shipyard);
        if (index > 0x11)
            return;
        const uint8_t kind = BuildingSightKind(index);
        const game::roles::IBuildingRole *sub = static_cast<game::simulation::CBuilding *>(obj)->role;
        switch (kind) {
        case 0: level = 0x14; break;
        case 1: level = 0x2D; break;
        case 2: if (sub == NULL || sub->hasTarget == 0) return; level = 0x23; break;
        case 3: if (sub == NULL || sub->hasTarget == 0) return; level = 0x28; break;
        case 4: if (sub == NULL || sub->hasTarget == 0) return; level = 0x2D; break;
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
    const int W = (::game::map::Landscape::Get().Size());
    uint8_t *levels = cellLevels;
    for (int i = 0; i < W * W; i++)
        levels[i] = 7;

    const int local = ::game::CPlayerManager::LocalPlayer();
    const uint32_t owner = alliesDontRevealFog != 0
        ? ((1u << (local & 31)) >> 1)
        : game::ai::AIMaskTables::PlayerMasks()[static_cast<uint32_t>(local)];
    const int B = W >> 4;
    const uint16_t *objectIds = game::map::Landscape::Get().TerritoryIndex();

    /* phase 1: the cells of the owner's blocks, whose tile record bit the owner has, lose their level */
    for (int r = 0; r < B; r++) {
        for (int c = 0; c < B; c++) {
            const uint8_t block = CTiling::BlockOwnerByte(128u * (uint32_t)r + 2u * (uint32_t)c);
            if ((block & (uint8_t)owner) == 0)
                continue;
            for (int y = 16 * r; y < 16 * r + 16; y++) {
                for (int x = 16 * c; x < 16 * c + 16; x++) {
                    const int idx = W * y + x;
                    const uint32_t id = objectIds[idx];
                    const uint32_t bit = (1u << ::game::map::TileRecord::At(id).OwningPlayer()) >> 1;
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
    const int count = SpreadCount();
    for (int r = 0; r < B; r++) {
        for (int c = 0; c < B; c++) {
            const uint8_t block = CTiling::BlockOwnerByte(128u * (uint32_t)r + 2u * (uint32_t)c);
            if (block == 0)
                continue;
            for (int y = 16 * r; y < 16 * r + 16; y++) {
                for (int x = 16 * c; x < 16 * c + 16; x++) {
                    const int idx = W * y + x;
                    if (levels[idx] != 0)
                        continue;
                    bool changed = false;
                    for (uint32_t k = 0; k < 6; k++) {
                        const int32_t offset = game::movement::WalkTables::NearOffsets()[k];
                        uint8_t *nb = &levels[idx + offset];
                        if (*nb > 1) {
                            *nb = 1;
                            changed = true;
                        }
                    }
                    if (changed && count >= 7) {
                        for (uint32_t k = 6; k < (uint32_t)count; k++) {
                            const int8_t *entry = game::movement::WalkTables::Spiral() + 4 * (k + 1);
                            const int nx = x + entry[0];
                            const int ny = y + entry[1];
                            const uint8_t level = static_cast<uint8_t>(entry[2]);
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
    const int W = (::game::map::Landscape::Get().Size());
    for (int i = start * W; i < end * W; i++) {
        const uint8_t level = cellLevels[i];
        cellLevels[i] = (uint8_t)((level & 7) | ((level << 3) & 0xFF));
    }
}

/* 0x51acd0 (ret 0) */
void CFogging::CopyLevelsToGrid()
{
    const int W = (::game::map::Landscape::Get().Size());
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
    const int W = (::game::map::Landscape::Get().Size());
    ClearSectorLevels();
    CopyLevelRows(0, W);
    for (int k = 0; k < 32; k++)
        ObjectSightPass(k);
    if (keepLoadedGrid == 0) {
        CopyLevelsToGrid();
        keepLoadedGrid = 0;
    }

    if (engine::IGfxEngine *gfx = engine::IGfxEngine::Current(); gfx != nullptr)
        gfx->SetFoggingFadingStep(0);

    ruleMode = FogRuleSwitchOnCounter;
    sliceStep = 0;
    switchCounter = 0;
    SetLifted(FogLift::Off);

    if (heapBlock28 != NULL && heapBlock2C != NULL) {
        uint32_t *src = (uint32_t *)heapBlock28;
        uint32_t *dst = (uint32_t *)heapBlock2C;
        dst[0] = src[0] ^ 0x90909090u;
        dst[1] = src[1] + 0x0A0A0A0Au;
    }

    heapCheckRuns = 0;
    EnableLandExploredCheck(0);
}

void CC_THISCALL S4R_CFogging_AttachGrid(CFogging *self, FogCell *grid, uint8_t *levels) { self->CFogging::AttachGrid(grid, levels); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_RefreshRows(CFogging *self, int startRow, int endRow) { self->RefreshRows(startRow, endRow); }
void CC_THISCALL S4R_CFogging_SwitchMode(CFogging *self) { self->CFogging::SwitchMode(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_CheckLandExplored(CFogging *self) { self->CheckLandExplored(); }
bool CC_THISCALL S4R_CFogging_IsSectorExplored(CFogging *self, int col, int row) { return self->IsSectorExplored(col, row); }
void CC_THISCALL S4R_CFogging_ClearSecondaryRows(CFogging *self, int startRow, int endRow) { self->ClearSecondaryRows(startRow, endRow); }
void CC_THISCALL S4R_CFogging_ClearSectorLevels(CFogging *self) { self->ClearSectorLevels(); }
void CC_THISCALL S4R_CFogging_CopyLevelRows(CFogging *self, int start, int end) { self->CopyLevelRows(start, end); }
void CC_THISCALL S4R_CFogging_CopyLevelsToGrid(CFogging *self) { self->CopyLevelsToGrid(); }
void CC_THISCALL S4R_CFogging_Update(CFogging *self) { self->CFogging::Update(); S4R_NO_TAIL_JUMP(); }

void CC_THISCALL S4R_CFogging_ObjectSightPass(CFogging *self, int arg) { self->ObjectSightPass(arg); }
void CC_THISCALL S4R_CFogging_SightRing(CFogging *self, int x, int y, uint32_t ring) { self->SightRing(x, y, ring); }
void CC_THISCALL S4R_CFogging_Spread(CFogging *self, int x, int y) { self->Spread(x, y); }
void CC_THISCALL S4R_CFogging_Stamp(CFogging *self, int x, int y, uint32_t level) { self->CFogging::Stamp(x, y, level); S4R_NO_TAIL_JUMP(); }

void CC_THISCALL S4R_CFogging_Reset(CFogging *self) { self->CFogging::Reset(); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CFogging_FillLevels(CFogging *self, int arg) { self->CFogging::FillLevels(arg); S4R_NO_TAIL_JUMP(); }
bool CC_THISCALL S4R_CFogging_IsCellVisible(CFogging *self, int x, int y) { auto result = self->CFogging::IsCellVisible(x, y); S4R_NO_TAIL_JUMP(); return result; }
