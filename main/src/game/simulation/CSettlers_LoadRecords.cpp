/*
 * CSettlers_LoadRecords.cpp - 0x457220 (thiscall on the settler manager, two stack arguments: the file and the chunk id; ret 8).
 * The name is a guess. The original asks the chunk finder (CMapFile::FindChunk, 0x4043E0) for the chunk of the id with the record
 * count as the extra word; then for each 6-byte record (x word, y word, kind byte, player byte) it adds an owner bucket entry
 * when the kind is 200 or more (AddToOwnerBucket on the owner tables at 0x731EF8, kind - 200, productKind -1, weight 0), or a
 * settler when the kind is below 67 (CSettlers::AddSettler with count 0). Last, the chunk is released (CMapFile::ReleaseChunk).
 * The original's eax after the release is the release's result (the address of a local); it is returned as is.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/AddToOwnerBucket.hpp"
#include "game/simulation/CSettlers_LoadRecords.hpp"
#include "io/CMapFile.hpp"

namespace game::simulation {

namespace {

constexpr uint32_t RECORD_SIZE = 6;        /* one record: x (word), y (word), kind (byte), player (byte) */
constexpr uint32_t RECORD_OFFSET_X = 0;
constexpr uint32_t RECORD_OFFSET_Y = 2;
constexpr uint32_t RECORD_OFFSET_KIND = 4;
constexpr uint32_t RECORD_OFFSET_PLAYER = 5;
constexpr uint32_t KIND_BUCKET_BASE = 200; /* kinds from 200 on are owner bucket entries of kind - 200 */
constexpr uint32_t SETTLER_KIND_COUNT = 67; /* kinds below 67 are settlers (the grids have 67 columns) */
const uint32_t OWNER_TABLES_ADDR = EXE_ADDRESS(0x00731EF8u);
constexpr uint32_t PRODUCT_KIND_NONE = 0xFFFFFFFFu;

/* little-endian reads of the record fields (the records are not aligned) */
uint32_t ReadWord(const uint8_t *p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8);
}

uint32_t ReadByte(const uint8_t *p)
{
    return p[0];
}

void *OwnerTables()
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(OWNER_TABLES_ADDR));
}

}

/* the body of 0x457220: the records of the chunk, then the release */
uint32_t LoadRecords(CSettlers &self, io::CMapFile &file, uint32_t id)
{
    uint32_t count = 0;
    const uint8_t *records = file.FindChunk(id, 0, &count, nullptr);
    const int32_t recordCount = static_cast<int32_t>(count);
    for (int32_t i = 0; i < recordCount; ++i) {
        const uint8_t *rec = records + static_cast<uint32_t>(i) * RECORD_SIZE;
        const uint32_t x = ReadWord(rec + RECORD_OFFSET_X);
        const uint32_t y = ReadWord(rec + RECORD_OFFSET_Y);
        const uint32_t kind = ReadByte(rec + RECORD_OFFSET_KIND);
        const uint32_t player = ReadByte(rec + RECORD_OFFSET_PLAYER);
        if (kind >= KIND_BUCKET_BASE) {
            AddToOwnerBucket(OwnerTables(), x, y, player, kind - KIND_BUCKET_BASE, PRODUCT_KIND_NONE, 0);
        } else if (kind < SETTLER_KIND_COUNT) {
            self.AddSettler(x, y, player, kind, 0);
        }
    }
    return file.ReleaseChunk(id, 0);
}

}

uint32_t CC_THISCALL S4R_CSettlers_LoadRecords(game::simulation::CSettlers *self, io::CMapFile *file, uint32_t id)
{
    return game::simulation::LoadRecords(*self, *file, id);
}
