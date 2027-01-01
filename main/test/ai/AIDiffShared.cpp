#include "ai/AIDiffShared.hpp"
#include "ai/AIDiffGroups.hpp"
#include <string.h>
#include "msvc6_heap.h"

namespace game::ai {

namespace {

/* a local generator (not the AI's): the test must not change the game's random state */
uint32_t g_state = 0x2545F491u;

} /* namespace */

uint32_t NextRandom()
{
    g_state ^= g_state << 13;
    g_state ^= g_state >> 17;
    g_state ^= g_state << 5;
    return g_state;
}

uint8_t *VisitCell(int x, int y)
{
    return reinterpret_cast<uint8_t *>(0x007DB3A8u) + 42u * ((static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x));
}

void DrawVisitPlan(VisitPlan &p, int t)
{
    const int sc = t % 10;
    int x = 0;
    int y = 0;
    if (sc == 0) {
        const uint32_t v = NextRandom() % 4u;
        x = static_cast<int>(NextRandom() % 16u);
        if (v == 0)
            x = 16;
        else if (v == 3)
            x = 0xFFFF;
        else
            y = (v == 1) ? -1 : 16;
    } else {
        x = 1 + static_cast<int>(NextRandom() % 14u);
        y = 1 + static_cast<int>(NextRandom() % 14u);
    }
    p.packed = (static_cast<uint32_t>(y) << 16) | static_cast<uint32_t>(x);
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx) {
            uint8_t *c = p.cell[yy][xx];
            for (int k = 0; k < 5; ++k)
                c[k] = static_cast<uint8_t>(NextRandom() & 1u);
            p.word[yy][xx] = 0;
        }
    p.recN = 3u + (NextRandom() & 1u);
    for (uint32_t i = 0; i < 4; ++i) {
        const uint32_t kx = NextRandom() % 16u, ky = NextRandom() % 16u;
        p.rec[i] = (static_cast<uint64_t>(NextRandom() % 4u) << 32) | ((ky << 16) | kx);
    }
    if (sc != 0) {
        for (int yy = 0; yy < 18; ++yy)
            for (int xx = 0; xx < 18; ++xx) {
                uint8_t *c = p.cell[yy][xx];
                if (sc == 1)
                    c[0] = 0;   /* no neighbour with an entry byte: the marked test of 0x5012D0 fails */
                else if (sc == 2) {
                    c[0] = 1;   /* every neighbour is marked and unflagged */
                    c[1] = c[2] = c[3] = c[4] = 0;
                }
            }
        uint8_t *probed = p.cell[y][x];
        const bool pathB = sc == 1 || sc == 2;
        if (pathB) {
            probed[0] = 0;
            probed[1] = probed[2] = probed[3] = probed[4] = 0;
            if (sc == 2) {
                probed[1] = 1;
                probed[4] = 1;   /* the flagged cell goes to the id and search vectors */
            }
        } else {
            const bool flagged = sc == 3;
            probed[0] = 1;
            probed[1] = probed[2] = probed[3] = flagged ? 1 : 0;
            probed[4] = flagged ? 1 : 0;
            p.word[y][x] = (sc == 6) ? 0 : 1;
            p.rec[0] = (static_cast<uint64_t>(sc == 7 ? 2u : 0u) << 32) | p.packed;
            p.word[y - 1][x] = (sc == 4) ? 2 : 0;
            p.word[y + 1][x] = (sc == 5) ? 3 : 0;
            p.rec[1] = (static_cast<uint64_t>(sc == 4 ? 1u : 0u) << 32) | (static_cast<uint32_t>(y - 1) << 16) | static_cast<uint32_t>(x);
            p.rec[2] = (static_cast<uint64_t>(sc == 5 ? 2u : 0u) << 32) | (static_cast<uint32_t>(y + 1) << 16) | static_cast<uint32_t>(x);
        }
    }
    p.idsN = NextRandom() % 4u;
    p.searchN = NextRandom() % 4u;
    p.cellsN = NextRandom() % 3u;
    for (uint32_t i = 0; i < 4; ++i) {
        p.ids[i] = (NextRandom() % 16u) | ((NextRandom() % 16u) << 16);
        p.second[i] = NextRandom();
        p.search[i] = (NextRandom() % 16u) | ((NextRandom() % 16u) << 16);
        p.cells[i] = NextRandom() % 9u;
    }
    if (NextRandom() & 1u) {
        p.ids[0] = p.packed;   /* the id is present: the flagged insert skips it */
        if (p.idsN == 0)
            p.idsN = 1;
    }
    if (NextRandom() & 1u) {
        p.search[0] = p.packed;
        if (p.searchN == 0)
            p.searchN = 1;
    }
    for (uint32_t i = 0; i < 4096; ++i)
        p.table[i] = (NextRandom() & 1u) ? static_cast<uint16_t>(1u + NextRandom() % 9u) : 0u;
    if (sc != 0) {
        const uint32_t idx = (static_cast<uint32_t>(y) << 6) + static_cast<uint32_t>(x);
        p.table[idx] = (sc == 9) ? 5 : 0;
    }
}

const uint8_t *VisitVectorFirst(const uint8_t *self, uint32_t off)
{
    return *reinterpret_cast<const uint8_t *const *>(self + off + 4);
}

uint32_t VisitVectorCount(const uint8_t *self, uint32_t off, uint32_t elem)
{
    const uint8_t *first = VisitVectorFirst(self, off);
    const uint8_t *last = *reinterpret_cast<const uint8_t *const *>(self + off + 8);
    return first ? static_cast<uint32_t>((last - first) / static_cast<long>(elem)) : 0u;
}

void SetVisitVector(uint8_t *self, uint32_t off, const void *data, uint32_t count, uint32_t elem)
{
    /* two elements of room beyond the count, so the one insertion of the visit does not reallocate */
    uint8_t *store = static_cast<uint8_t *>(game_new(elem * (count + 2u)));
    if (count)
        memcpy(store, data, elem * count);
    *reinterpret_cast<uint8_t **>(self + off + 4) = store;
    *reinterpret_cast<uint8_t **>(self + off + 8) = store + elem * count;
    *reinterpret_cast<uint8_t **>(self + off + 12) = store + elem * (count + 2u);
}

void BuildVisitState(uint8_t *self, const VisitPlan &p)
{
    memset(self, 0, 0x4100);
    *reinterpret_cast<int32_t *>(self + 8) = 16;
    *reinterpret_cast<int32_t *>(self + 0xC) = 16;
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx)
            *reinterpret_cast<uint16_t *>(self + 0x28 + ((yy << 6) + xx) * 2) = p.word[yy][xx];
    SetVisitVector(self, 0x2028, p.rec, p.recN, 8);
    SetVisitVector(self, 0x2038, p.ids, p.idsN, 4);
    SetVisitVector(self, 0x2048, p.second, p.idsN, 4);
    SetVisitVector(self, 0x2058, p.search, p.searchN, 4);
    SetVisitVector(self, 0x2074, p.cells, p.cellsN, 4);
    memcpy(self + 0x2084, p.table, sizeof p.table);
    for (int yy = 0; yy < 18; ++yy)
        for (int xx = 0; xx < 18; ++xx) {
            uint8_t *cell = VisitCell(xx, yy);
            const uint8_t *c = p.cell[yy][xx];
            cell[0x20] = c[0];
            cell[0x21] = c[1];
            cell[0x22] = c[2];
            cell[0x23] = c[3];
            cell[0x27] = c[4];
        }
}

void CollectVisitState(const uint8_t *self, VisitState &o)
{
    memset(&o, 0, sizeof o);
    memcpy(o.head, self, sizeof o.head);
    memcpy(o.words, self + 0x28, sizeof o.words);
    memcpy(o.table2, self + 0x2084, sizeof o.table2);
    o.recCount = VisitVectorCount(self, 0x2028, 8);
    const uint64_t *recs = reinterpret_cast<const uint64_t *>(VisitVectorFirst(self, 0x2028));
    for (uint32_t i = 0; i < o.recCount && i < 8; ++i)
        o.recs[i] = recs[i] & 0xFFFFFFFFFFFFull;   /* the record is 6 bytes: the key and the value word */
    o.idsN = VisitVectorCount(self, 0x2038, 4);
    o.secondN = VisitVectorCount(self, 0x2048, 4);
    o.searchN = VisitVectorCount(self, 0x2058, 4);
    o.cellsN = VisitVectorCount(self, 0x2074, 4);
    const uint32_t *ids = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2038));
    const uint32_t *second = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2048));
    const uint32_t *search = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2058));
    const uint32_t *cells = reinterpret_cast<const uint32_t *>(VisitVectorFirst(self, 0x2074));
    for (uint32_t i = 0; i < 8; ++i) {
        if (i < o.idsN) o.ids[i] = ids[i];
        if (i < o.secondN) o.second[i] = second[i];
        if (i < o.searchN) o.search[i] = search[i];
        if (i < o.cellsN) o.cells[i] = cells[i];
    }
}

void FreeVisitVectors(const uint8_t *self)
{
    static const uint32_t offs[] = {0x2028, 0x2038, 0x2048, 0x2058, 0x2074};
    for (uint32_t off : offs)
        if (const uint8_t *first = VisitVectorFirst(self, off))
            game_delete(const_cast<uint8_t *>(first));
}

void CountVisitEffects(const VisitPlan &p, const VisitState &o, int effects[9], bool &outside)
{
    const int32_t x = static_cast<int32_t>(p.packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(p.packed) >> 16;
    outside = x >= 16 || y < 0 || y >= 16;
    if (outside) {
        effects[8]++;
        return;
    }
    bool none = true;
    if (o.recCount > p.recN) { effects[1]++; none = false; }
    bool set4 = false, set1 = false;
    for (uint32_t i = 0; i < o.recCount && i < 8; ++i) {
        const uint64_t pre = i < p.recN ? (p.rec[i] & 0xFFFFFFFFFFFFull) : 0u;   /* an appended record starts at 0 */
        if (o.recs[i] != pre) {
            const uint32_t value = static_cast<uint32_t>((o.recs[i] >> 32) & 0xFFFFu);
            if (value == 4) set4 = true;
            else if (value == 1) set1 = true;
        }
    }
    if (set4) { effects[2]++; none = false; }
    if (set1) { effects[3]++; none = false; }
    if (o.idsN > p.idsN) { effects[4]++; none = false; }
    if (o.searchN > p.searchN) { effects[5]++; none = false; }
    if (o.cellsN > p.cellsN) { effects[6]++; none = false; }
    if (memcmp(o.table2, p.table, sizeof p.table) != 0) { effects[7]++; none = false; }
    if (none)
        effects[0]++;
}

uint32_t g_tilingMask = 0;
uint32_t g_tilingCalls = 0;
uint32_t g_tilingTrue = 0;
uint32_t g_tilingSum = 0;
void *g_fakeVtbl[9];
void *g_fakeObject[1];

bool CC_THISCALL FakeTilingSlot8(void *, int32_t x, int32_t y, int32_t nx, int32_t ny)
{
    const uint32_t key = static_cast<uint32_t>(x) * 131u + static_cast<uint32_t>(y) * 31u
                       + static_cast<uint32_t>(nx) * 7u + static_cast<uint32_t>(ny) * 3u;
    const bool answer = ((g_tilingMask >> (key & 31u)) & 1u) != 0;
    ++g_tilingCalls;
    if (answer)
        ++g_tilingTrue;
    g_tilingSum = g_tilingSum * 1000003u + key;
    return answer;
}

uint32_t PackVisit(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
}

/* 0x5F916C holds the CTiling object pointer in read-only data: the page is made writable for the write and restored after */
void SetTilingObject(void *obj)
{
    DWORD old = 0;
    VirtualProtect(reinterpret_cast<LPVOID>(0x005F916Cu), sizeof(void *), PAGE_READWRITE, &old);
    *reinterpret_cast<void **>(0x005F916Cu) = obj;
    VirtualProtect(reinterpret_cast<LPVOID>(0x005F916Cu), sizeof(void *), old, &old);
}

} /* namespace game::ai */
