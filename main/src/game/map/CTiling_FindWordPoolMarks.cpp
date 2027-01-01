/* game/map/CTiling_FindWordPoolMarks.cpp - CTiling::FindWordPoolMarks, the original at 0x51ED70 (cdecl, no arguments, plain ret).
 * The word pool at 0x873E04 is read as bytes: the head byte at 0x873E09, then every 4 bytes after it (the pool words are 2 bytes;
 * the scan takes every second word). The first-free mark is the word index (a count of 2-byte words, starting at 2) of the first
 * byte below 0xFE; the top mark is the last index that passes the second scan, plus 2. The second scan runs only while the index is
 * at most 0x3FFFD and stops at the address 0x8F3DFF. Bytes are compared unsigned (jae). The name is a guess from the two marks.
 */
#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "game/map/CTiling.hpp"

namespace game::map {

void CTiling::FindWordPoolMarks()
{
    constexpr uint8_t kFreeByteLimit = 0xFE;
    const uintptr_t kPoolHeadByte = reinterpret_cast<uintptr_t>(::game::map::CTilingState::Instance().wordPool) + 5; /* 0x873E09 */
    const uintptr_t kPoolSecondScanStart = reinterpret_cast<uintptr_t>(::game::map::CTilingState::Instance().wordPool) + 1; /* 0x873E05 */
    const uintptr_t kPoolScanEnd = reinterpret_cast<uintptr_t>(::game::map::CTilingState::Instance().wordPool) + 0x7FFFB; /* 0x8F3DFF */
    constexpr int32_t kSecondScanLastIndex = 0x3FFFD;

    int32_t firstFreeMark = 2;
    const uint8_t *cursor = reinterpret_cast<const uint8_t *>(kPoolHeadByte);
    if (*cursor < kFreeByteLimit)
    {
        uint8_t next;
        do
        {
            next = cursor[4];
            cursor += 4;
            firstFreeMark += 2;
        } while (next < kFreeByteLimit);
    }

    int32_t lastFreeIndex = firstFreeMark - 2;
    int32_t index = firstFreeMark;
    if (firstFreeMark <= kSecondScanLastIndex)
    {
        const uint8_t *entry = reinterpret_cast<const uint8_t *>(kPoolSecondScanStart + 2u * static_cast<uintptr_t>(firstFreeMark));
        do
        {
            if (*entry < kFreeByteLimit)
                lastFreeIndex = index;
            entry += 4;
            index += 2;
        } while (reinterpret_cast<uintptr_t>(entry) <= kPoolScanEnd);
    }

    WordPoolFirstFree() = firstFreeMark;
    WordPoolTop() = lastFreeIndex + 2;
}

} // namespace game::map

/* hook entry: 0x51ED70 (see CTiling::FindWordPoolMarks) */
void CC_CDECL S4R_CTiling_FindWordPoolMarks()
{
    game::map::CTiling::FindWordPoolMarks();
    S4R_NO_TAIL_JUMP();
}
