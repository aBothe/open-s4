/*
 * MapCatalog_ReadSetup.cpp - the setup reader of MapAccess.dll's catalog (engine::mapaccess::MapCatalog), listing 0x19C02EA0.
 * Its caller is the open function 0x19C01120 region (called with ecx = 0x19C09CF8, the catalog).
 */
#include "msvc6.h"
#include "engine/WinApi.hpp"
#include <windows.h>
#include <string.h>
#include "engine/mapaccess/MapCatalog.hpp"
#include "engine/mapaccess/RebuiltMapAccess.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the name of a setup is 33 bytes, the player cells of a setup 16 bytes (their used part is 2 * recordCount) */
const unsigned kSetupNameBytes = 33;
const unsigned kSetupCellStride = 16;
const unsigned kSetupCellOffset = 0x2B2;
const unsigned kSetupCount = 10;

} /* namespace */

/* 0x19C02EA0: thiscall, eight stack arguments; ret 0x20. The listing (the arguments in order): index = high word of indexDword; index >= 10
   gives 0. ReadFile(file, buffer, count, &readCount, 0); the result is kept for the return value. UnpackInPlace(buffer, count, inSize).
   memcpy(SetupName(index), buffer, 33); if index + 1 > setupCount then setupCount = index + 1; memcpy(this + 0x2B2 + 16 * index,
   buffer + 33, 2 * GetRecordCount()). Return the ReadFile result. */
int CC_THISCALL S4R_MapCatalog_ReadSetup(MapCatalog *self, uint8_t *buffer, void *file, uint32_t indexDword, unsigned count, int inSize,
                                         uint32_t unusedSixth, uint32_t unusedSeventh, uint32_t unusedEighth)
{
    (void)unusedSixth;
    (void)unusedSeventh;
    (void)unusedEighth;
    const unsigned index = (indexDword >> 16) & 0xFFFF;
    if (index >= kSetupCount) {
        S4R_NO_TAIL_JUMP();
        return 0;
    }
    DWORD readCount = 0;
    const int readOk = engine::winapi::kernel32::ReadFile(file, buffer, count, &readCount, nullptr);
    (void)RebuiltMapAccess::UnpackInPlace(buffer, static_cast<int>(count), inSize);
    memcpy(self->SetupName(index), buffer, kSetupNameBytes);
    if (index + 1 > self->GetSetupCount())
        self->setupCount = index + 1;
    const unsigned cellBytes = 2 * self->GetRecordCount();
    memcpy(reinterpret_cast<uint8_t *>(self) + kSetupCellOffset + kSetupCellStride * index, buffer + kSetupNameBytes, cellBytes);
    S4R_NO_TAIL_JUMP();
    return readOk;
}

} /* namespace mapaccess */
} /* namespace engine */
