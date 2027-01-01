/**
 * @file CPileManager_LoadStartPiles.cpp
 * @brief CPileManager::LoadStartPiles (0x41B940, thiscall, ret 8; see CPileManager.hpp). The name is a guess.
 */

#include "msvc6.h"
#include "game/simulation/CPileManager.hpp"
#include "io/CMapFile.hpp"

namespace game::simulation {

namespace {
/* the chunk of the records (the literal id of the original's FindChunk call) */
constexpr uint32_t kRecordChunkId = 9u;
/* one record: word x (+0), word y (+2), byte kind (+4), byte amount (+5), byte flag (+6) */
constexpr uint32_t kRecordSize = 8u;
constexpr uint8_t kFlagRoleThree = 0xFEu;
} // namespace

/* 0x41B940 (thiscall, two stack arguments; ret 8): the second argument is not read. */
uint32_t CPileManager::LoadStartPiles(io::CMapFile &file, unsigned unusedArgument)
{
    (void)unusedArgument;
    uint32_t count = 0;
    uint8_t *const records = file.FindChunk(kRecordChunkId, 0u, &count, nullptr);

    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t *const record = records + kRecordSize * i;
        const uint16_t x = *reinterpret_cast<const uint16_t *>(record);
        const uint16_t y = *reinterpret_cast<const uint16_t *>(record + 2);
        const uint8_t kind = record[4];
        const uint8_t amount = record[5];
        const unsigned roleKind = record[6] == kFlagRoleThree ? 3u : 2u;
        Create(x, y, kind, amount, roleKind, 0, 0, 0, 0);
    }

    /* the original leaves the count in eax after a loop, and the chunk pointer when there is no record */
    return count > 0 ? count : static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records));
}

} // namespace game::simulation

/* the hook entry (thiscall, two stack arguments; ret 8) */
uint32_t CC_THISCALL S4R_CPileManager_LoadStartPiles(game::simulation::CPileManager *self, io::CMapFile *file, unsigned unusedArgument)
{
    return self->LoadStartPiles(*file, unusedArgument);
}
