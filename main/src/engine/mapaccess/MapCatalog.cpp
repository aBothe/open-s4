/*
 * MapCatalog.cpp - the reset and the two chunk readers of the map catalog (engine::mapaccess::MapCatalog).
 */
#include <windows.h>
#include <string.h>
#include "engine/mapaccess/MapCatalog.hpp"
#include "engine/mapaccess/MapReader.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C028B0: for players 1..8 the record is a = 0, b = c = 0x80, name zeroed (strncpy of an empty string, 33 bytes) and
   the cells of all ten setups flag1 = 1, flag2 = 0; then the first 0x14A bytes (setup names and record 0) are zeroed */
void MapCatalog::Reset()
{
    setupCount  = 1;
    recordCount = 1;
    for (unsigned player = 1; player <= 8; player++) {
        Record &record = RecordAt(player);
        record.a = 0;
        record.b = 0x80;
        record.c = 0x80;
        memset(record.name, 0, sizeof record.name);
        for (unsigned setup = 0; setup < kSetupCount; setup++) {
            Flag1(player, setup) = 1;
            Flag2(player, setup) = 0;
        }
    }
    memset(this, 0, 0x14A);
}

int MapCatalog::ReadRecords(uint8_t *buffer, void *file, unsigned packedSize, int unpackedSize, unsigned recordCountFromFile)
{
    recordCount = recordCountFromFile;
    DWORD readCount = 0;
    const int readOk = ReadFile(file, buffer, packedSize, &readCount, nullptr);
    /* the result of the unpacking is not tested */
    (void)MapReader::UnpackInPlace(buffer, static_cast<int>(packedSize), unpackedSize);
    memcpy(&records[1], buffer, sizeof(Record) * recordCount);
    return readOk;
}

int MapCatalog::ReadSetup(uint8_t *buffer, void *file, unsigned index, unsigned packedSize, int unpackedSize)
{
    if (index >= kSetupCount)
        return 0;
    DWORD readCount = 0;
    const int readOk = ReadFile(file, buffer, packedSize, &readCount, nullptr);
    (void)MapReader::UnpackInPlace(buffer, static_cast<int>(packedSize), unpackedSize);
    memcpy(SetupName(index), buffer, kSetupNameBytes);
    if (index + 1 > setupCount)
        setupCount = index + 1;
    memcpy(&setupCells[16 * index], buffer + kSetupNameBytes, 2 * recordCount);
    return readOk;
}

} /* namespace mapaccess */
} /* namespace engine */
