/**
 * @file SaveGameWriter_Objects.cpp
 * @brief -
 * @details
 *   the deco objects chunk (0x40E120, chunk 0xA4): its own text header (the manager's flag as a bool, then the count of the entries with flag 0x20), per entry a bool from +0x44 and the entry's Save; the mask is restored at the end. Checked: a save with it (413899 bytes) loads in the rebuilt game (the mission runs); the text is not compared with the original
 *
 *   the flying entities chunk (0x46EE00, chunk 0xA8): the entries with flag 0x40 from index 1, each one's Save, then the two 18-int tables of the manager (+4 and +0x4C) as " <value> "; no zero character and no mask restore (as the original). Checked: a save with it (413867 bytes) loads in the rebuilt game (the mission runs); the text is not compared with the original
 *
 *   the settlers chunk (0x454B30, chunk 0xA1): the entries with flag 0x01 from index 1, each one's Save, then three tables of 9 * 0x43 ints of the manager (+0x1C, +0x988, +0x12F4) as " <value> ", a zero character; no mask restore (as the original). Checked: a save with it (414135 bytes) loads in the rebuilt game (the mission runs); the text is not compared with the original
 *
 *   the buildings chunks (0x423F30): chunk 0xA2 is text (" 2 ", the manager's tables of ints and unsigned values, the count and the Save of the entries with flag 8 or 10, a zero character; the mask restored); chunk 0xB6 is 0x44112 bytes of binary copied from three regions of the manager with the words 0x3443 and 0x5115 at the ends. Checked: a save with it (413572 bytes) loads in the rebuilt game (the mission runs); the texts and the binary are not compared with the original
 *
 *   the map objects chunk (0x475610, chunk 0xAA): " 1 " and the globals 0x62C978, 0x778A50, 0x778A54, 0x62C97C, 0x62C980, the manager's +0x10 and 0x20, then 32 records of each of two lists (+4 and +0x18, 0x30 bytes each): the count at +0x2C and the elements of a deque of unsigned shorts (blocks of 0x800; the iterator at +8, +0xC, +0x10, end at +0x1C) as " <value> "; a zero character; the mask restored. The stream is constructed with a count of 0x40100. Checked: a save with it (414290 bytes) loads in the rebuilt game (the mission runs); the text is not compared with the original
 *
 *   the eco sectors chunk (0x4A0140, chunk 0xB4) with its pre-pass (0x4A1E40): the 0x4000-entry table from the grid at 0x83DC2C and the tile records, the sectors' +8 values; the text of the manager's values, the sectors' Saves, nine values and nine lists of unsigned shorts; the mask restored. Checked: the pre-pass values (35674, 42189) match the original's in a trace; a save with it loads in the rebuilt game (the mission runs); the text is not compared with the original
 *
 *   the text chunks of the shared object list (CObjectList) that animals, piles and vehicles share: " 1 <count> ", each matching object's Save into the ostrstream (its vtable slot 1), a zero character, the text as a chunk with its length; optional restore of the exception mask (the piles' and vehicles' `EBX & 7`). Checked with the save below
 *
 *   the vehicles chunk (0x46B7A0, chunk 0xA6): entries with the flag 0x02 or 0x04, through ObjectText.cpp. Checked: a save with the animals, piles and vehicles writers (413864 bytes) loads in the rebuilt game (the mission runs); the texts are not compared with the original
 *
 *   the piles chunk (0x41AD60, chunk 0xA3): the same ostrstream text as the animals, with the entries of flag 0x10; its end restores the exception mask saved at the start (the original's `EBX & 7`) before the stream is destroyed. Checked: a save with it is 2 KB larger in the test mission and loads in the rebuilt game (the mission runs)
 *
 *   the animals chunk (0x414EA0, chunk 0xA5): the count of the animals with the flag 0x80, each one's Save into the text stream (their own Save is the animal class's, still original), written with the packed-format record writer. Checked: a save with it loads in the rebuilt game (the mission runs); the text itself is not compared (the mission may have no animals)
 */

/*
 * SaveGameWriter_Objects.cpp - the object lists of a save (the part of SaveGameWriter that writes the animals, piles,
 * vehicles, deco objects, settlers, flying entities, buildings, map objects and eco sectors). The bodies are the
 * original's chunk writers, rebuilt as methods: each one writes its text into an ostrstream (io/stream/COStrStream)
 * and writes it with the chunk file (SaveGameWriter::File). The hook entry points at the end of the file are the
 * original addresses of the parts; they forward to the methods.
 *
 * The shared object list is CObjectList (last index CObjectList::LastId). The objects' own Save functions are their classes'
 * (still original).
 */
#include "game/map/TileRecord.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/buildings/CBuildingLists.hpp"
#include "msvc6_stream.h"
#include "util/GameHeap.hpp"
#include "io/CMapFile.hpp"
#include "msvc6_deque.h"
#include "io/stream/COStrStream.hpp"
#include "game/savegame/SaveGameWriter.hpp"
#include "game/simulation/CObjectView.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace game {
namespace savegame {


/* ---------- the helpers shared by the parts ---------- */

/* one block of the text: a space, the value, a space */
static void BlockInt(io::stream::COStrStream &s, int v)
{
    s.Stream() << (char)(' ') << (int)(v) << (char)(' ');
}

static void BlockUint(io::stream::COStrStream &s, uint32_t v)
{
    s.Stream() << (char)(' ') << (unsigned)(v) << (char)(' ');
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
    static_cast<game::simulation::ObjectBase *>(object)->WriteSaveRecord(s->Stream()); /* slot 1 */
}

/* the text of the objects of the shared list whose flag (+0xA) matches: " 1 <count> " then each matching object's Save
 * into the stream, then a zero character; the text goes out as chunk `chunk` with its length. When restoreMask is set,
 * the stream's exception mask goes back to its value before the writer changed it. */
void SaveGameWriter::WriteObjectText(void *manager, unsigned chunk, game::simulation::ObjectKind kind, bool restoreMask)
{
    (void)manager;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    s.Stream() << (char)(' ') << (unsigned)(1) << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(kind);
    s.Stream() << (char)(' ') << (unsigned)(count) << (char)(' ');
    game::simulation::CObjectView::ForEach(kind, SaveObjectCallback, &s);
    s.Stream().OutPut('\0');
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
    s.Stream() << (char)(' ');
    s.Stream().OutBoolByte(static_cast<uint8_t>(static_cast<game::simulation::IDecoObject *>(object)->buildOver));
    s.Stream() << (char)(' ');
    /* slot 1 stays virtual: CHive, CMushroom, CPlant, CShadowHerb, CStone and CTree override CDecoObject::Save */
    static_cast<game::simulation::ObjectBase *>(object)->WriteSaveRecord(s.Stream());
}

void SaveGameWriter::SaveDecoObjects(game::simulation::CDecoObjects *manager)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    s.Stream() << (char)(' ') << (unsigned)(1) << (char)(' ') << (char)(' ');
    s.Stream().OutBoolByte(manager->isObjectInfoLoaded);
    s.Stream() << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::DecoObject);
    s.Stream() << (char)(' ') << (unsigned)(count) << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::DecoObject, SaveDecoCallback, &s);
    s.Stream().OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA4, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

/* ---------- the settlers (0x454B30, chunk 0xA1) ---------- */

void SaveGameWriter::SaveSettlers(game::simulation::CSettlers *manager)
{
    io::stream::COStrStream s;
    s.Construct();
    s.Stream() << (char)(' ') << (unsigned)(1) << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::Settler, 1);
    s.Stream() << (char)(' ') << (unsigned)(count) << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::Settler, SaveObjectCallback, &s, 1);
    for (int t = 0; t < 3; t++) {
        for (int k = 0; k < 9 * 0x43; k++) {
            s.Stream() << (char)(' ') << (int)(manager->grids[t][k]) << (char)(' ');
        }
    }
    s.Stream().OutPut('\0');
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
    s.Stream() << (char)(' ') << (unsigned)(1) << (char)(' ');
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::FlyingEntity, 1);
    s.Stream() << (char)(' ') << (unsigned)(count) << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::FlyingEntity, SaveObjectCallback, &s, 1);
    for (int j = 0; j < 18; j++) {
        s.Stream() << (char)(' ') << (int)(*(int *)((char *)manager + 4 + 4 * j)) << (char)(' ');
    }
    for (int j = 0; j < 18; j++) {
        s.Stream() << (char)(' ') << (int)(*(int *)((char *)manager + 0x4C + 4 * j)) << (char)(' ');
    }
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA8, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}

/* ---------- the buildings (0x423F30, chunks 0xA2 and 0xB6) ---------- */

void SaveGameWriter::SaveBuildings(const game::buildings::CBuildingLists &lists)
{
    using game::buildings::CBuildingLists;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    s.Stream() << (char)(' ') << (unsigned)(2) << (char)(' ');
    for (int i = 0; i < CBuildingLists::kPlayers; i++) {
        s.Stream() << (char)(' ') << (int)(lists.manakopterHallTime[i]) << (char)(' ') << (char)(' ') << (int)(lists.manakopterHallCount[i]) << (char)(' ');
        for (int k = 0; k < CBuildingLists::kHallsPerPlayer; k++) {
            s.Stream() << (char)(' ') << (int)(lists.manakopterHalls[i][k]) << (char)(' ');
        }
    }
    s.Stream() << (char)(' ') << (int)(lists.buildingCount) << (char)(' ');
    for (int i = 0; i < CBuildingLists::kPlayers; i++) {
        for (int k = 0; k < CBuildingLists::kBuildingTypes; k++) {
            s.Stream() << (char)(' ') << (unsigned)(lists.first[i][k]) << (char)(' ');
        }
    }
    for (int i = 0; i < CBuildingLists::kPlayers; i++) {
        for (int k = 0; k < CBuildingLists::kBuildingTypes; k++) {
            s.Stream() << (char)(' ') << (unsigned)(lists.counts[i][k].underConstruction) << (char)(' ');
            s.Stream() << (char)(' ') << (unsigned)(lists.counts[i][k].finished) << (char)(' ');
        }
    }
    for (int i = 0; i < CBuildingLists::kPlayers; i++) {
        for (int k = 0; k < CBuildingLists::kBuildingTypes; k++) {
            s.Stream() << (char)(' ') << (int)(lists.cursor[i][k]) << (char)(' ');
        }
    }
    unsigned count = game::simulation::CObjectView::Count(game::simulation::ObjectKind::Building);
    s.Stream() << (char)(' ') << (unsigned)(count) << (char)(' ');
    game::simulation::CObjectView::ForEach(game::simulation::ObjectKind::Building, SaveObjectCallback, &s);
    s.Stream().OutPut('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xA2, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);

    /* the binary chunk 0xB6 (0x44112 bytes): a word, the two scratch grids, the site grids, and the word 0x5115 at the end */
    const unsigned size = 0x44112;
    uint8_t *buf = util::NewBytes<uint8_t>(size);
    *(uint16_t *)(buf + 0) = 0x3443;
    CopyBytes(buf + 0x002, lists.scratchHeights, sizeof(lists.scratchHeights));
    CopyBytes(buf + 0x402, lists.scratchMarks, sizeof(lists.scratchMarks));
    CopyBytes(buf + 0x802, lists.siteGrids, sizeof(lists.siteGrids));
    static_assert(0x802 + sizeof(lists.siteGrids) == 0x44110, "the site grids end where the end word starts");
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
        s.Stream() << (char)(' ') << (unsigned)(rec->count) << (char)(' ');

        uint16_t *cur = rec->begin.cur;
        uint16_t *blockEnd = rec->begin.blockEnd;
        uint16_t **node = rec->begin.node;
        uint16_t *end = rec->end.cur;
        while (cur != end) {
            s.Stream() << (char)(' ') << (uint16_t)(*cur) << (char)(' ');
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
    BlockInt(s, game::simulation::CObjectList::SearchStart());
    BlockInt(s, game::simulation::CObjectList::LastId());
    BlockInt(s, game::simulation::CObjectList::PeakId());
    BlockInt(s, game::simulation::CObjectList::NextSerial());
    BlockUint(s, game::simulation::CMapObjectMgr::LogicCrc());
    BlockUint(s, *(uint32_t *)((char *)manager + 0x10));
    BlockUint(s, 0x20);
    WriteDequeRecords(s, *(const char *const *)((char *)manager + 0x04));
    BlockUint(s, 0x20);
    WriteDequeRecords(s, *(const char *const *)((char *)manager + 0x18));
    s.Stream().OutPut('\0');
    unsigned length = s.PCount();
    s.Freeze(true);
    file_->WriteChunk(0xAA, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

/* ---------- the eco sectors (0x4A0140, chunk 0xB4) ---------- */

/* 0x4A1E40: the pre-pass: a table T of 0x4000 ints (all -1) from the grid at 0x83DC2C (size/16 by size/16 dwords, rows
 * 0x100 bytes apart, the low word of each the first record of a chain of TileRecords, linked by nextId; s is a record's
 * ecoSector). For each record whose s has T[s] < 0: T[s] = y * size + x. Then sector i
 * (1-based) of the manager gets T[i] at its +8. Known deviation: a sector id of 0x4000 or more is not stored (the
 * original writes past the table on the stack; not reachable with the game's data). */
void SaveGameWriter::PrepareEcoSectors(void *manager)
{
    int32_t *m = (int32_t *)manager;
    const int size = game::map::Landscape::Get().Size();
    const int rows = size >> 4;
    static int32_t table[0x4000];
    for (int k = 0; k < 0x4000; k++)
        table[k] = -1;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < rows; c++) {
            uint32_t id = game::map::CTiling::BlockTileHead(r * 64 + c);
            while (id != 0) {
                const game::map::TileRecord &record = ::game::map::TileRecord::At(id);
                uint32_t s = record.EcoSector();
                if (s > 0 && s < 0x4000 && table[s] < 0) {
                    const game::map::MapPosition at = record.Position();
                    table[s] = at.Y() * size + at.X();
                }
                id = record.NextId();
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
            static_cast<game::ecosector::CEcoSector *>(sector)->Save(s.Stream()); /* slot 1 */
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
            s.Stream() << (char)(' ') << (uint16_t)(*p) << (char)(' ');
        }
    }
    s.Stream().OutPut('\0');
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

/* 0x4A1E40 (thiscall, the manager in ecx; ret 0): the hook for the pre-pass; the body is PrepareEcoSectors */
void CC_THISCALL S4R_SaveGameWriter_PrepareEcoSectors(void *manager)
{
    game::savegame::SaveGameWriter::PrepareEcoSectors(manager);
    S4R_NO_TAIL_JUMP();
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
    game::savegame::SaveGameWriter(f).SaveDecoObjects(static_cast<game::simulation::CDecoObjects *>(self));
}

void CC_THISCALL S4R_Settlers_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveSettlers(static_cast<game::simulation::CSettlers *>(self));
}

void CC_THISCALL S4R_FlyingEntities_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveFlyingEntities(self);
}

void CC_THISCALL S4R_Buildings_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveBuildings(*static_cast<const game::buildings::CBuildingLists *>(self));
}

void CC_THISCALL S4R_MapObjects_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveMapObjects(self);
}

void CC_THISCALL S4R_EcoSectors_Save(void *self, io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveEcoSectors(self);
}
