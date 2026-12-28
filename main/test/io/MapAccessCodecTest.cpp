/**
 * @file MapAccessCodecTest.cpp
 * @brief test (not part of the game)
 * @details
 *   S4REBUILD_MAPTEST=1: packs and unpacks test data through the C interface of MapAccess.dll and logs one line with the
 *   sizes and checksums per case. Compiled only by `build.cmd test`. The addresses reach the rebuilt or the original code
 *   according to the installed hooks, so two runs (all hooks, and the MapAccess codec hooks named in S4REBUILD_SKIP) must
 *   log identical "mapaccess codec:" lines.
 */
#ifdef S4R_TESTS

#include <windows.h>
#include "s4.h"
#include "PackedTestData.hpp"

namespace {

/* the C interface of MapAccess.dll (all cdecl) */
using CompressorNewFn = void *(CC_CDECL *)();                                                                   /* 0x19C03060 */
using CompressBoundFn = unsigned(CC_CDECL *)(unsigned size);                                                    /* 0x19C03080 */
using CompressFn = unsigned(CC_CDECL *)(void *compressor, uint8_t *out, const uint8_t *in, unsigned size);      /* 0x19C03090 */
using ObjectDeleteFn = void(CC_CDECL *)(void *object);                                                          /* 0x19C030B0, 0x19C03110 */
using DecompressorNewFn = void *(CC_CDECL *)();                                                                 /* 0x19C030D0 */
using DecompressFn = int32_t(CC_CDECL *)(void *decompressor, uint8_t *out, int32_t *outLeft, const uint8_t *in,
                                         int32_t *inLeft);                                                      /* 0x19C030F0 */

uint32_t Checksum(const uint8_t *bytes, unsigned count)
{
    uint32_t sum = 2166136261u;
    for (unsigned i = 0; i < count; i++)
        sum = (sum ^ bytes[i]) * 16777619u;
    return sum;
}

} /* namespace */

void S4R_MapAccessCodecSelfTest()
{
    if (GetModuleHandleA("MapAccess.dll") != reinterpret_cast<HMODULE>(0x19C00000)) {
        S4R_Log("mapaccess codec: MapAccess.dll is not at 0x19C00000");
        return;
    }
    const auto compressorNew = reinterpret_cast<CompressorNewFn>(0x19C03060);
    const auto compressBound = reinterpret_cast<CompressBoundFn>(0x19C03080);
    const auto compress = reinterpret_cast<CompressFn>(0x19C03090);
    const auto compressorDelete = reinterpret_cast<ObjectDeleteFn>(0x19C030B0);
    const auto decompressorNew = reinterpret_cast<DecompressorNewFn>(0x19C030D0);
    const auto decompress = reinterpret_cast<DecompressFn>(0x19C030F0);
    const auto decompressorDelete = reinterpret_cast<ObjectDeleteFn>(0x19C03110);

    /* several blocks through one pair of objects, so the window wraps and the code tables are rebuilt */
    static const unsigned kSizes[] = {1, 4, 5, 6, 100, 4096, 65535, 65536, 70000, 300000, 17};
    const unsigned kLargest = 300000;
    const unsigned kCapacity = kLargest + kLargest / 2 + 0x40;
    uint8_t *memory = static_cast<uint8_t *>(VirtualAlloc(nullptr, kCapacity * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (memory == nullptr)
        return;
    uint8_t *input = memory;
    uint8_t *packed = memory + kCapacity;
    uint8_t *output = memory + kCapacity * 2;
    uint8_t *damaged = memory + kCapacity * 3;

    unsigned cases = 0;
    unsigned bad = 0;
    for (int kind = 0; kind < test::kKinds; kind++) {
        void *compressor = compressorNew();
        void *decompressor = decompressorNew();
        test::PackedRng random = {0x1234567u + kind};
        for (const unsigned size : kSizes) {
            test::PackedFill(input, size, kind, random);
            const unsigned packedSize = compress(compressor, packed, input, size);
            int32_t outLeft = static_cast<int32_t>(size);
            int32_t inLeft = static_cast<int32_t>(packedSize);
            const int32_t result = decompress(decompressor, output, &outLeft, packed, &inLeft);
            unsigned same = 0;
            while (same < size && output[same] == input[same])
                same++;
            cases++;
            if (result == 0 || same != size)
                bad++;
            S4R_Log("mapaccess codec: kind=%s size=%u bound=%u packed=%u sum=%08X result=%d outLeft=%d inLeft=%d same=%u",
                    test::PackedKindName(kind), size, compressBound(size), packedSize, Checksum(packed, packedSize), result,
                    outLeft, inLeft, same);

            /* a damaged and a truncated record, each on a fresh decompressor: only the result and the counts are logged,
             * since a damaged record can copy window bytes that no one wrote */
            if (size >= 100) {
                for (int variant = 0; variant < 2; variant++) {
                    for (unsigned i = 0; i < packedSize; i++)
                        damaged[i] = packed[i];
                    unsigned damagedSize = packedSize;
                    if (variant == 0)
                        damaged[packedSize / 2] ^= 0x5A;
                    else
                        damagedSize = packedSize / 2;
                    void *fresh = decompressorNew();
                    int32_t damagedOut = static_cast<int32_t>(size);
                    int32_t damagedIn = static_cast<int32_t>(damagedSize);
                    const int32_t damagedResult = decompress(fresh, output, &damagedOut, damaged, &damagedIn);
                    S4R_Log("mapaccess codec: kind=%s size=%u variant=%d result=%d outLeft=%d inLeft=%d",
                            test::PackedKindName(kind), size, variant, damagedResult, damagedOut, damagedIn);
                    decompressorDelete(fresh);
                }
            }
        }
        compressorDelete(compressor);
        decompressorDelete(decompressor);
    }
    VirtualFree(memory, 0, MEM_RELEASE);
    S4R_Log("mapaccess codec done: %u cases, %u bad round trips", cases, bad);
}

#endif
