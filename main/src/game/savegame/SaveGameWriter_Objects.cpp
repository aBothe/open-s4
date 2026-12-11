/*
 * SaveGameWriter_Objects.cpp - the object lists of a save (the part of SaveGameWriter that writes the animals, piles,
 * vehicles, deco objects, settlers, flying entities, buildings, map objects and eco sectors). The bodies are the
 * original's chunk writers, rebuilt as methods: each one writes its text into an ostrstream (io/stream/COStrStream)
 * and writes it with the chunk file (SaveGameWriter::File). The hook entry points at the end of the file are the
 * original addresses of the parts; they forward to the methods.
 *
 * The shared object list is at 0x738A4C (last index at 0x778A50). The objects' own Save functions are their classes'
 * (still original).
 */
#include "s4.h"
#include "msvc6_stream.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"
#include "msvc6_deque.h"
#include "io/stream/COStrStream.hpp"
#include "game/savegame/SaveGameWriter.hpp"
#include "game/CObjectView.hpp"

namespace game {
namespace savegame {


/* ---------- the helpers shared by the parts ---------- */

/* one block of the text: a space, the value, a space */
static void BlockInt(io::stream::COStrStream &s, int v)
{
    *s.Stream() << (char)(' ');
    *s.Stream() << (int)(v);
    *s.Stream() << (char)(' ');
}

static void BlockUint(io::stream::COStrStream &s, uint32_t v)
{
    *s.Stream() << (char)(' ');
    *s.Stream() << (unsigned)(v);
    *s.Stream() << (char)(' ');
}

static void CopyBytes(void *dst, const void *src, unsigned n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (unsigned i = 0; i < n; i++)
        d[i] = s[i];
}

/* the object's Save (its vtable slot 1) into the stream that ctx points to (a COStrStream) */
static void SaveObjectCallback(void *object, void *ctx)
{
    io::stream::COStrStream *s = (io::stream::COStrStream *)ctx;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(object, 1))(object, s->Stream());
}

/* the text of the objects of the shared list whose flag (+0xA) matches: " 1 <count> " then each matching object's Save
 * into the stream, then a zero character; the text goes out as chunk `chunk` with its length. When restoreMask is set,
 * the stream's exception mask goes back to its value before the writer changed it. */
void SaveGameWriter::WriteObjectText(void *manager, unsigned chunk, game::simulation::ObjectKind kind, bool restoreMask)
{
    (void)manager;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    msvc6::OStream *r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(1));
    *s.Stream() << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(kind);
    r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(count));
    *s.Stream() << (char)(' ');
    game::simulation::CObjectView::ForEach(kind, SaveObjectCallback, &s);
    s.Stream()->OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(chunk, 0, length, s.Str(), 0);
    s.Freeze(false);
    if (restoreMask)
        s.RestoreMask(oldMask);
    s.Destroy();
}

/* ---------- the animals, piles and vehicles: the shared text ---------- */

/* 0x414EA0: chunk 0xA5 */
void SaveGameWriter::SaveAnimals(void *manager)
{
    WriteObjectText(manager, 0xA5, game::simulation::ObjectKind::Animal, false);
}

/* 0x41AD60: chunk 0xA3 */
void SaveGameWriter::SavePiles(void *manager)
{
    WriteObjectText(manager, 0xA3, game::simulation::ObjectKind::Pile, true);
}

/* 0x46B7A0: chunk 0xA6 */
void SaveGameWriter::SaveVehicles(void *manager)
{
    WriteObjectText(manager, 0xA6, game::simulation::ObjectKind::Vehicle, true);
}

/* ---------- the deco objects (0x40E120, chunk 0xA4): its own header ---------- */

/* one deco object: its flag at +0x44 as a bool, then its Save */
static void SaveDecoCallback(void *object, void *ctx)
{
    io::stream::COStrStream &s = *(io::stream::COStrStream *)ctx;
    *s.Stream() << (char)(' ');
    s.Stream()->OutBoolByte(*(uint8_t *)((char *)object + 0x44));
    *s.Stream() << (char)(' ');
    ((void (CC_THISCALL *)(void *, void *))VFUNC(object, 1))(object, s.Stream());
}

void SaveGameWriter::SaveDecoObjects(void *manager)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    msvc6::OStream *r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(1));
    *s.Stream() << (char)(' ');
    *s.Stream() << (char)(' ');
    s.Stream()->OutBoolByte(*(uint8_t *)((char *)manager + 0x1C));
    *s.Stream() << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::DecoObject);
    *s.Stream() << (char)(' ');
    r = &(*r << (unsigned)(count));
    *s.Stream() << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::DecoObject, SaveDecoCallback, &s);
    s.Stream()->OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA4, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

/* ---------- the settlers (0x454B30, chunk 0xA1) ---------- */

void SaveGameWriter::SaveSettlers(void *manager)
{
    io::stream::COStrStream s;
    s.Construct();
    msvc6::OStream *r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(1));
    *s.Stream() << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::Settler, 1);
    r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(count));
    *s.Stream() << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::Settler, SaveObjectCallback, &s, 1);
    static const uint32_t tableOffsets[3] = {0x1C, 0x988, 0x12F4};
    for (int t = 0; t < 3; t++) {
        for (int k = 0; k < 9 * 0x43; k++) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (int)(*(int *)((char *)manager + tableOffsets[t] + 4 * k));
            *s.Stream() << (char)(' ');
        }
    }
    s.Stream()->OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA1, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}

/* ---------- the flying entities (0x46EE00, chunk 0xA8) ---------- */

void SaveGameWriter::SaveFlyingEntities(void *manager)
{
    io::stream::COStrStream s;
    s.Construct();
    msvc6::OStream *r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(1));
    *s.Stream() << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::FlyingEntity, 1);
    r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(count));
    *s.Stream() << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::FlyingEntity, SaveObjectCallback, &s, 1);
    for (int j = 0; j < 18; j++) {
        *s.Stream() << (char)(' ');
        *s.Stream() << (int)(*(int *)((char *)manager + 4 + 4 * j));
        *s.Stream() << (char)(' ');
    }
    for (int j = 0; j < 18; j++) {
        *s.Stream() << (char)(' ');
        *s.Stream() << (int)(*(int *)((char *)manager + 0x4C + 4 * j));
        *s.Stream() << (char)(' ');
    }
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA8, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}

/* ---------- the buildings (0x423F30, chunks 0xA2 and 0xB6) ---------- */

void SaveGameWriter::SaveBuildings(void *manager)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    char *m = (char *)manager;
    msvc6::OStream *r = &(*s.Stream() << (char)(' '));
    r = &(*r << (unsigned)(2));
    *s.Stream() << (char)(' ');
    for (int i = 0; i < 9; i++) {
        *s.Stream() << (char)(' ');
        *s.Stream() << (int)(*(int *)(m + 0x472D0 + 4 * i));
        *s.Stream() << (char)(' ');
        *s.Stream() << (char)(' ');
        *s.Stream() << (int)(*(int *)(m + 0x472AC + 4 * i));
        *s.Stream() << (char)(' ');
        for (int k = 0; k < 0x14; k++) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (int)(*(int *)(m + 0x46FDC + (k + i * 0x14) * 4));
            *s.Stream() << (char)(' ');
        }
    }
    *s.Stream() << (char)(' ');
    *s.Stream() << (int)(*(int *)(m + 0x18));
    *s.Stream() << (char)(' ');
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (unsigned)(*(uint32_t *)(m + 0x1C + (k + i * 0x53) * 4));
            *s.Stream() << (char)(' ');
        }
    }
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            for (int j = 0; j < 2; j++) {
                *s.Stream() << (char)(' ');
                *s.Stream() << (unsigned)(*(uint32_t *)(m + (j + 0x2F2 + (k + i * 0x53) * 2) * 4));
                *s.Stream() << (char)(' ');
            }
        }
    }
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (int)(*(int *)(m + 0x2320 + (k + i * 0x53) * 4));
            *s.Stream() << (char)(' ');
        }
    }
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::Building);
    *s.Stream() << (char)(' ');
    r = &(*r << (unsigned)(count));
    *s.Stream() << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::Building, SaveObjectCallback, &s);
    s.Stream()->OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA2, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);

    /* the binary chunk 0xB6 (0x44112 bytes): a word, the 0x400 bytes at +0x467DB and at +0x46BDB, 0x4390C bytes at
     * +0x2ECD, a word from +0x467D9, and the word 0x5115 at the end */
    const unsigned size = 0x44112;
    uint8_t *buf = util::NewBytes<uint8_t>(size);
    *(uint16_t *)(buf + 0) = 0x3443;
    CopyBytes(buf + 0x002, m + 0x467DB, 0x400);
    CopyBytes(buf + 0x402, m + 0x46BDB, 0x400);
    CopyBytes(buf + 0x802, m + 0x2ECD, 0x10E43 * 4);
    *(uint16_t *)(buf + 0x4410E) = *(const uint16_t *)(m + 0x467D9);
    *(uint16_t *)(buf + 0x44110) = 0x5115;
    file_->WriteChunk(0xB6, 0, size, buf, 0);
    game_delete(buf);
    s.Destroy();
}

/* ---------- the map objects (0x475610, chunk 0xAA) ---------- */

/* the elements of one list: 32 records of 0x30 bytes (the count at +0x2C, a deque of unsigned shorts in blocks of 0x800:
 * the block end at +8, the current position at +0xC, the map slot at +0x10, the end at +0x1C) */
static void WriteDequeRecords(io::stream::COStrStream &s, const char *base)
{
    for (int i = 0; i < 0x20; i++) {
        const msvc6::DequeRecord<uint16_t> *rec = (const msvc6::DequeRecord<uint16_t> *)(base + i * 0x30);
        msvc6::OStream *r = &(*s.Stream() << (char)(' '));
        r = &(*r << (unsigned)(rec->count));
        *s.Stream() << (char)(' ');

        uint16_t *cur = rec->begin.cur;
        uint16_t *blockEnd = rec->begin.blockEnd;
        uint16_t **node = rec->begin.node;
        uint16_t *end = rec->end.cur;
        while (cur != end) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (uint16_t)(*cur);
            *s.Stream() << (char)(' ');
            cur++;
            if (cur == blockEnd) {
                node++;
                cur = *node;
                blockEnd = cur + MSVC_DEQUE_BLOCK_BYTES / sizeof(uint16_t);
            }
        }
    }
}

void SaveGameWriter::SaveMapObjects(void *manager)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct(0x40100);
    BlockUint(s, 1);
    BlockInt(s, GAME_VAR(int, 0x0062C978));
    BlockInt(s, GAME_VAR(int, 0x00778A50));
    BlockInt(s, GAME_VAR(int, 0x00778A54));
    BlockInt(s, GAME_VAR(int, 0x0062C97C));
    BlockUint(s, GAME_VAR(uint32_t, 0x0062C980));
    BlockUint(s, *(uint32_t *)((char *)manager + 0x10));
    BlockUint(s, 0x20);
    WriteDequeRecords(s, *(const char *const *)((char *)manager + 0x04));
    BlockUint(s, 0x20);
    WriteDequeRecords(s, *(const char *const *)((char *)manager + 0x18));
    s.Stream()->OutPut('\0');
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xAA, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

/* ---------- the eco sectors (0x4A0140, chunk 0xB4) ---------- */

/* 0x4A1E40: the pre-pass: a table T of 0x4000 ints (all -1) from the grid at 0x83DC2C (size/16 by size/16 dwords, rows
 * 0x100 bytes apart, the low word of each the first record of a chain of link records at 0x9040F8, 20 bytes each: the
 * dword at +4 has the sector id s in its high word, the dword at +8 has the row y in its high word and the column x in
 * its low word, the word at +0xE the next id). For each record whose s has T[s] < 0: T[s] = y * size + x. Then sector i
 * (1-based) of the manager gets T[i] at its +8. Known deviation: a sector id of 0x4000 or more is not stored (the
 * original writes past the table on the stack; not reachable with the game's data). */
void SaveGameWriter::PrepareEcoSectors(void *manager)
{
    int32_t *m = (int32_t *)manager;
    const int size = GAME_VAR(int, 0x006829A8);
    const int rows = size >> 4;
    static int32_t table[0x4000];
    for (int k = 0; k < 0x4000; k++)
        table[k] = -1;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < rows; c++) {
            uint32_t id = *(const uint16_t *)((const uint8_t *)0x0083DC2C + r * 0x100 + c * 4);
            while (id != 0) {
                const uint8_t *rec = (const uint8_t *)0x009040F8 + 20 * id;
                uint32_t s = *(const uint32_t *)(rec + 4) >> 16;
                if (s > 0 && s < 0x4000 && table[s] < 0) {
                    uint32_t pos = *(const uint32_t *)(rec + 8);
                    table[s] = (int32_t)(int16_t)(pos >> 16) * size + (int32_t)(pos & 0xFFFF);
                }
                id = *(const uint16_t *)(rec + 0xE);
            }
        }
    }
    int count = m[2];
    for (int i = 0; i < count; i++) {
        void *sector = (void *)m[6 + i];
        if (sector != 0)
            *(int32_t *)((char *)sector + 8) = table[1 + i];
    }
}

/* the text: " 3 ", the manager's values at +0, +4, +8 (the sector count), +0xC and +0x10, the count of the non-empty
 * sectors, each of their Save, the value at +0x14, " 4 ", " 9 ", the nine values at +0x18 + 4 * i, " 9 ", then nine
 * lists: the count (end - begin) / 2 and the elements of the unsigned shorts between begin (+0x10040 + 16 * i) and end
 * (+0x10044 + 16 * i). A zero character ends the text. */
void SaveGameWriter::SaveEcoSectors(void *manager)
{
    PrepareEcoSectors(manager);
    const int *m = (const int *)manager;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct(0x40000);
    BlockUint(s, 3);
    BlockInt(s, m[0]);
    BlockInt(s, m[1]);
    BlockInt(s, m[2]);
    BlockInt(s, m[3]);
    BlockInt(s, m[4]);
    int count = 0;
    for (int i = 1; i <= m[2]; i++) {
        if (m[i + 5] != 0)
            count++;
    }
    BlockInt(s, count);
    for (int i = 1; i <= m[2]; i++) {
        void *sector = (void *)m[i + 5];
        if (sector != 0)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(sector, 1))(sector, s.Stream());
    }
    BlockInt(s, m[0x4005]);
    BlockUint(s, 4);
    BlockUint(s, 9);
    for (int i = 0; i < 9; i++)
        BlockInt(s, m[0x4006 + i]);
    BlockUint(s, 9);
    for (int i = 0; i < 9; i++) {
        const uint16_t *begin = (const uint16_t *)(uintptr_t)m[0x4010 + 4 * i];
        const uint16_t *end = (const uint16_t *)(uintptr_t)m[0x4011 + 4 * i];
        int n = begin == 0 ? 0 : (int)((intptr_t)end - (intptr_t)begin) >> 1;
        BlockInt(s, n);
        for (const uint16_t *p = begin; p != end && n > 0; p++) {
            *s.Stream() << (char)(' ');
            *s.Stream() << (uint16_t)(*p);
            *s.Stream() << (char)(' ');
        }
    }
    s.Stream()->OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xB4, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

}
}

/* ---------- the hook entry points: the original addresses of the parts, forwarding to the methods ---------- */

void CC_THISCALL S4R_Animals_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveAnimals(self);
}

void CC_THISCALL S4R_Piles_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SavePiles(self);
}

void CC_THISCALL S4R_Vehicles_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveVehicles(self);
}

void CC_THISCALL S4R_DecoObjects_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveDecoObjects(self);
}

void CC_THISCALL S4R_Settlers_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveSettlers(self);
}

void CC_THISCALL S4R_FlyingEntities_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveFlyingEntities(self);
}

void CC_THISCALL S4R_Buildings_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveBuildings(self);
}

void CC_THISCALL S4R_MapObjects_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveMapObjects(self);
}

void CC_THISCALL S4R_EcoSectors_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveEcoSectors(self);
}
