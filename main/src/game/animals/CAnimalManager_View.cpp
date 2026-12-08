/*
 * game/animals/CAnimalManager_View.cpp - the view spawns of the animal manager (called by CAnimalManager::Update, see
 * CAnimalManager_Update.cpp): CAnimalManager::ViewSpawnCells (0x4172D0), ViewSpawnBlock (0x417590), SpawnKindAt
 * (0x4173C0) and PlaceKind (0x415910). The view spawns use the screen's middle (IGfxEngine::GetClosestMapPoint) and
 * their own generator (the object's +0x17C seed and +0x180 counter, not the game's). The names of the last three are
 * guesses (no RTTI). The order of the draws is the original's: the seed trace of a mission depends on it.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/CAnimal.hpp"

namespace game {
namespace animals {

#define LCG_MUL          0x6C078965u                       /* the generator's multiplier (seed * LCG_MUL + 1) */
#define MAP_WIDTH_VAR    (*(int *)0x006829A8)              /* the map width in cells (64 per row in the tables) */
#define MAP_LEVEL        ((uint8_t *)0x0086ADBC)           /* a byte per cell: above 100 takes a view spawn */
#define BLOCK_WORDS      GAME_VAR(uint16_t *, 0x00A094C8)  /* a word per cell: 0xC000 bits and a low nibble */
#define CELL_FLAGS_VAR   GAME_VAR(uint8_t *, 0x00681CF0)   /* the cell flag bytes (bit 4: not free for these spawns) */
#define TERRAIN_VAR      GAME_VAR(uint8_t *, 0x00681E0C)   /* the terrain byte per cell (low nibble: the level) */
#define CELL_RECORD_WORD0(idx) (*(uint16_t *)((uint8_t *)0x007DB3A8 + (idx) * 42))

/* 0x4172D0 (thiscall, no arguments): the cell at the screen's middle (x, y in blocks of 16 around the closest map point,
   each offset by three draws of 0..7) gets SpawnKindAt when its map level is above 100. The counter goes up by two. */
void CAnimalManager::ViewSpawnCells()
{
    int halfH = g_pGfxEngine->GetOutputHeight() / 2;
    int halfW = g_pGfxEngine->GetOutputWidth() / 2;
    int mapX = 0, mapY = 0;
    g_pGfxEngine->GetClosestMapPoint(halfW, halfH, mapX, mapY);

    int      cnt   = viewCounter + 1;
    uint32_t seed1 = viewSeed * LCG_MUL + 1;
    viewSeed       = seed1;
    viewCounter    = cnt;
    int x = (mapX >> 4) + (int)((seed1 >> 16) & 7) - 4;

    uint32_t seed2 = seed1 * LCG_MUL + 1;
    viewSeed       = seed2;
    viewCounter    = cnt + 1;
    int y = (mapY >> 4) + (int)((seed2 >> 16) & 7) - 4;

    if (x < 0 || x >= cellsX || y < 0 || y >= cellsY)
        return;
    if (MAP_LEVEL[y * 64 + x] * 2 > 200)
        SpawnKindAt(x, y);
}

/* 0x417590 (thiscall, no arguments): the block at the screen's middle (bx, by from the closest map point and two draws
   of 0..3) is scanned cell by cell (16 rows of 16, each cell with one draw of 0..5). The first cell whose terrain
   nibble is above the fish minimum and that has no flag 4 gets PlaceKind (kind 15, n = its draw). */
void CAnimalManager::ViewSpawnBlock()
{
    int W = MAP_WIDTH_VAR;
    int halfH = g_pGfxEngine->GetOutputHeight() / 2;
    int halfW = g_pGfxEngine->GetOutputWidth() / 2;
    int mapX = 0, mapY = 0;
    g_pGfxEngine->GetClosestMapPoint(halfW, halfH, mapX, mapY);

    int      cnt0  = viewCounter;
    uint32_t seed1 = viewSeed * LCG_MUL + 1;
    viewSeed       = seed1;
    viewCounter    = cnt0 + 1;
    int bx = (mapX >> 4) + (int)((seed1 >> 16) & 3) - 2;

    uint32_t seed2 = seed1 * LCG_MUL + 1;
    viewSeed       = seed2;
    viewCounter    = cnt0 + 2;
    int by = (mapY >> 4) + (int)((seed2 >> 16) & 3) - 2;

    if (bx < 0 || bx >= cellsX || by < 0 || by >= cellsY)
        return;
    if (CELL_RECORD_WORD0(by * 64 + bx) == 0)
        return;

    int base = (by * W + bx) * 16;
    for (int k = 0; k < 16; k++) {
        for (int j = 0; j < 16; j++) {
            int idx = base + k * W + j;
            uint32_t s = viewSeed * LCG_MUL + 1;
            viewSeed = s;
            viewCounter = viewCounter + 1;
            int r6 = (int)((s >> 16) % 6);
            uint8_t al = TERRAIN_VAR[idx];
            int t = (al & 0xF0) ? 0 : (al & 0xF);
            if (t > fishMin && (CELL_FLAGS_VAR[idx] & 4) == 0) {
                PlaceKind(bx * 16 + j, by * 16 + k, r6, 15);
                return;
            }
        }
    }
}

/* 0x4173C0 (thiscall, two arguments: x, y of a block). The seed step decides: when the high word of the seed is below
   0x28F (about 1 in 100), the kind is 11 with n = 2; otherwise the kind is drawn from the view list tableA[7] and n is
   a draw of 0..5. Then a draw gives the offset dx (0..15) and dy (0..15) of a 5x5 area of the block: every word of the
   area must have its bits 15,14 set and 9,8 clear, and a low nibble of 0 or 11. Then PlaceKind (16 cells of the
   block per coordinate, the offsets + 2). */
void CAnimalManager::SpawnKindAt(int x, int y)
{
    int W = MAP_WIDTH_VAR;
    int cnt = viewCounter + 1;
    uint32_t s1 = viewSeed * LCG_MUL + 1;
    viewCounter = cnt;
    viewSeed    = s1;

    int kind, n;
    if ((s1 & 0xFFFF0000u) < 0x028F0000u) {
        kind = 11;
        n = 2;
    } else {
        int c = viewCounter;   /* cnt, one more than the start of the spawn */
        util::DwordVector *list = tableA[7];
        if (list->begin == 0)
            return;
        int size = (int)(list->end - list->begin);
        if (size == 0)
            return;

        uint32_t s2 = viewSeed * LCG_MUL + 1;
        viewCounter = c + 1;
        viewSeed    = s2;
        kind = (int)list->begin[(s2 >> 16) % (uint32_t)size];

        uint32_t s3 = s2 * LCG_MUL + 1;
        viewCounter = c + 2;
        viewSeed    = s3;
        n = (int)((s3 >> 16) % 6);
    }

    int cc = viewCounter;
    viewCounter = cc + 1;
    uint32_t s4 = viewSeed * LCG_MUL + 1;
    viewSeed    = s4;
    int dx = (int)((s4 >> 16) & 0xF);
    viewCounter = cc + 2;
    uint32_t s5 = viewSeed * LCG_MUL + 1;
    viewSeed    = s5;
    int yy = (int)((s5 >> 16) & 0xF);

    uint16_t *p = BLOCK_WORDS + ((y * W + x) * 16 + yy * W + dx);
    for (int r = 0; r < 5; r++) {
        for (int c2 = 0; c2 < 5; c2++) {
            uint16_t w = p[r * W + c2];
            if (w < 0xC000)
                return;
            if ((w & 0xC300) != 0xC000)
                return;
            int t = w & 0xF;
            if (t != 0 && t != 11)
                return;
        }
    }
    PlaceKind((x << 4) + dx + 2, (y << 4) + yy + 2, n, kind);
}

/* 0x415910 (thiscall, four arguments: x, y, n, kind): the cell (x, y) must be on the map (both below the map width).
   The kind's table count (KindTableCount) is the first argument of the virtual method at slot 8 of the effects object
   (CEffects, vtable 0x5D6F74, method 0x4A38F0; the object at +0x24 of the logic object at 0xA32A28), called with
   (count, 0, x, y, n, 0). That is a separate subsystem (the effects), not rebuilt. Returns the method's result. */
int CAnimalManager::PlaceKind(int x, int y, int n, int kind)
{
    int W = MAP_WIDTH_VAR;
    if (!((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)W))
        return 0;
    uint32_t count = KindTableCount(GAME_VAR(void *, 0x00A32A1C), kind);
    void *logic = GAME_VAR(void *, 0x00A32A28);
    void *obj = *(void **)((char *)logic + 0x24);
    return ((int (CC_THISCALL *)(void *, int, int, int, int, int, int))VFUNC(obj, 8))(obj, (int)count, 0, x, y, n, 0);
}

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CAnimalManager_ViewSpawnCells(game::animals::CAnimalManager *self) { self->ViewSpawnCells(); }
void CC_THISCALL S4R_CAnimalManager_ViewSpawnBlock(game::animals::CAnimalManager *self) { self->ViewSpawnBlock(); }
void CC_THISCALL S4R_CAnimalManager_SpawnKindAt(game::animals::CAnimalManager *self, int x, int y) { self->SpawnKindAt(x, y); }
int CC_THISCALL S4R_CAnimalManager_PlaceKind(game::animals::CAnimalManager *self, int x, int y, int n, int kind)
{
    return self->PlaceKind(x, y, n, kind);
}
