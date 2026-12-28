/*
 * MapAccessCompressor_Compress.cpp - MapAccessCompressor::Compress (0x19C03AD0, thiscall: out, in, size; ret 0xC), the packer
 * of MapAccess.dll. The listing is followed block by block:
 *   the search: a hash chain with one candidate per hash (head = fillWords, the window is 64 KB), up to 0x209 bytes;
 *   the overlap extension (a match that reaches the current position), then the back extension into the literals before advance;
 *   the lazy match: a match of 4 or more is kept and the next position is tried (the saved one wins unless the new one is
 *   longer); the hash insert after a match (four inlined copies in the listing, one helper here);
 *   the literal tail (fewer than 5 bytes left, or the literals before advance when no match was taken).
 * The encoder is the local object at the listing's frame + 0x44: codeTable = the model (the same layout as the code table),
 * counts = model.counts, blockLeft = &model.limit, out is the cursor.
 * The SEH frame (handler 0x19C067F8) is not reproduced. Its only unwind action (0x19C067F0) runs lea ecx,[ebp-0x28] and jumps
 * to 0x19C04680, which is a bare ret, so the unwind has no effect and nothing in the body needs it.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessPackedCode.hpp"
#include "engine/mapaccess/MapAccessPackedCodeTable.hpp"
#include "engine/mapaccess/MapAccessPackedEncoder.hpp"
#include "engine/mapaccess/MapAccessCompressor.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the window's length and the "no candidate" value of the head table */
const int kWindowLength = 0x10000;
const uint32_t kNoCandidate = 0xFFFF;
/* the longest match (the listing's 0x209) and the cap of the first search position (0x40) */
const int kLongestMatch = 0x209;
const int kAdvanceCap = 0x40;
/* a match of at least this length is a lazy candidate (the listing's "cmp 4" tests: a length of 3 or less is not kept) */
const int kLazyLengthMinimum = 4;
/* above this many positions the hash insert is not walked but computed from the last position (the listing's 0x400) */
const int kLongHashInsert = 0x400;

inline uint32_t RotateLeftFive(uint32_t value) { return (value << 5) | (value >> 27); }
inline uint32_t RotateLeftTwentyFive(uint32_t value) { return (value << 25) | (value >> 7); }

/* the head table's index of a hash (the listing: (hash * 214013 + 0x269EC3) >> 17) */
inline uint32_t HashIndex(uint32_t hash) { return (hash * 0x343FDu + 0x269EC3u) >> 17; }

/* the hash of the five bytes at start, from zero (the listing's loop: hash = RotateLeftFive(hash ^ byte)) */
uint32_t HashFiveBytes(const uint8_t *start)
{
    uint32_t hash = 0;
    for (int index = 0; index < 5; index++)
        hash = RotateLeftFive(hash ^ start[index]);
    return hash;
}

/* the hash one position further: the byte at start[0] leaves the window of five bytes and start[5] enters */
inline uint32_t RollHash(const uint8_t *start, uint32_t hash)
{
    return RotateLeftFive(RotateLeftTwentyFive(start[0]) ^ start[5] ^ hash);
}

/* the window copy of length bytes from source at position (wrapping at 0x10000); position advances by length */
void CopyIntoWindow(uint8_t *window, uint32_t &position, const uint8_t *source, int length)
{
    int windowStart = static_cast<int>(position & 0xffff);
    if (windowStart + length <= kWindowLength) {
        for (int index = 0; index < length; index++)
            window[windowStart + index] = source[index];
    } else {
        int firstPart = kWindowLength - windowStart;
        for (int index = 0; index < firstPart; index++)
            window[windowStart + index] = source[index];
        for (int index = 0; index < length - firstPart; index++)
            window[index] = source[firstPart + index];
    }
    position += static_cast<uint32_t>(length);
}

/* the hash insert after a match whose first byte is at matchStart, which is at window position matchPosition: for index < count,
 * head[hash of matchStart + offset + index] = matchPosition + offset + index. offset is 1 for a match taken at matchStart and 2
 * for the saved lazy match. hashAtStart is the hash of the five bytes at matchStart. Returns the hash of the five bytes after
 * the inserted positions (0 when count is not positive). Counts above 0x400 are not walked: the hash is computed from the end. */
uint32_t InsertMatchHashes(uint16_t *head, const uint8_t *matchStart, int count, uint32_t matchPosition, int offset,
                           uint32_t hashAtStart)
{
    if (count <= 0)
        return 0;
    if (count > kLongHashInsert)
        return HashFiveBytes(matchStart + offset + count);
    uint32_t hash = hashAtStart;
    for (int step = 0; step < offset; step++)
        hash = RollHash(matchStart + step, hash);
    for (int index = 0; index < count; index++) {
        head[HashIndex(hash)] = static_cast<uint16_t>(matchPosition + static_cast<uint32_t>(offset + index));
        hash = RollHash(matchStart + offset + index, hash);
    }
    return hash;
}

/* a match of the given length and candidate, taken at advance: the literals before it, the match, the hash insert after it,
 * the window copy, and base moves past it. position is the window position of base + advance; hash is the hash there (updated) */
void EmitMatchAt(MapAccessPackedEncoder &encoder, uint8_t *window, uint16_t *head, uint32_t &position, const uint8_t *&base,
                 int remaining, int advance, int matchLength, uint32_t candidate, uint32_t &hash)
{
    const uint8_t *matchStart = base + advance;
    encoder.EmitRun(base, static_cast<uint32_t>(advance), static_cast<uint32_t>(matchLength - 4),
                    (position - candidate) & 0xffff);
    int count = matchLength - 1;
    if (remaining - advance - 1 < count)
        count = remaining - advance - 1;
    hash = InsertMatchHashes(head, matchStart, count, position, 1, hash);
    CopyIntoWindow(window, position, matchStart, matchLength);
    base += advance + matchLength;
}

} /* namespace */

/* 0x19C03AD0 (thiscall, three arguments; ret 0xC). See the file comment. */
int32_t MapAccessCompressor::Compress(uint8_t *out, const uint8_t *in, uint32_t size)
{
    MapAccessPackedEncoder encoder;
    encoder.codeTable = reinterpret_cast<MapAccessPackedCodeTable *>(&model);
    encoder.counts = model.counts;
    encoder.blockLeft = reinterpret_cast<int32_t *>(&model.limit);
    encoder.out = out;
    encoder.outBase = out;
    encoder.accumulator = 0;
    encoder.bits = 0;

    uint8_t *windowBytes = window;
    uint16_t *head = fillWords;
    uint32_t &position = this->position;

    const uint8_t *base = in;
    const uint8_t *end = in + size;
    /* the hash of the five bytes at base (the listing's loop from zero; only when five bytes are there) */
    uint32_t hash = size >= 5 ? HashFiveBytes(in) : 0;

    for (;;) {
        int remaining = static_cast<int>(end - base);
        if (remaining < 5)
            break;

        /* the advance cap: the last position that may start a search (listing 0x19C03B6B) */
        int advanceLimit = remaining - 5;
        if (advanceLimit > kAdvanceCap)
            advanceLimit = kAdvanceCap;

        int advance = 0;
        int lazyLength = 0;
        uint32_t lazyCandidate = 0;
        int lazyAdvance = 0;
        uint32_t lazyPosition = 0;
        uint32_t lazyHash = 0;
        bool backExtended = false;
        bool emitted = false;

        for (;;) {
            /* the search (listing 0x19C03B8D .. 0x19C03C05) */
            int matchLength = 0;
            uint32_t hashIndex = HashIndex(hash);
            uint32_t candidate = head[hashIndex];
            uint32_t current = position & 0xffff;
            head[hashIndex] = static_cast<uint16_t>(current);

            if (candidate != kNoCandidate && candidate != current) {
                const uint8_t *source = base + advance;
                uint32_t distance = (current - candidate) & 0xffff;
                int available = remaining - advance;
                int matchCap = static_cast<int>(distance) < available ? static_cast<int>(distance) : available;
                int limit = matchCap < kLongestMatch ? matchCap : kLongestMatch;

                /* the candidate's bytes: the window from candidate, wrapping at 0x10000 (listing 0x19C03C0E .. 0x19C03D46) */
                uint32_t bytesBeforeWrap = static_cast<uint32_t>(kWindowLength) - candidate;
                matchLength = limit;
                if (static_cast<int>(bytesBeforeWrap) < limit) {
                    bool mismatchFound = false;
                    for (uint32_t index = candidate; index < static_cast<uint32_t>(kWindowLength); index++) {
                        if (windowBytes[index] != source[index - candidate]) {
                            matchLength = static_cast<int>(index - candidate);
                            mismatchFound = true;
                            break;
                        }
                    }
                    if (!mismatchFound) {
                        int countAfterWrap = limit - kWindowLength + static_cast<int>(candidate);
                        for (int index = 0; index < countAfterWrap; index++) {
                            if (windowBytes[index] != source[bytesBeforeWrap + static_cast<uint32_t>(index)]) {
                                matchLength = static_cast<int>(bytesBeforeWrap) + index;
                                break;
                            }
                        }
                    }
                } else {
                    for (int index = 0; index < limit; index++) {
                        if (windowBytes[(candidate + static_cast<uint32_t>(index)) & 0xffff] != source[index]) {
                            matchLength = index;
                            break;
                        }
                    }
                }

                /* the match reaches the current position: extend it over the overlap (listing 0x19C03C5C .. 0x19C03D42) */
                if (((candidate + static_cast<uint32_t>(matchLength)) & 0xffff) == current) {
                    int lengthRoom = kLongestMatch - matchLength;
                    int inputRoom = remaining - matchLength - advance;
                    int extensionLimit = lengthRoom < inputRoom ? lengthRoom : inputRoom;
                    int overlapExtension = 0;
                    if (extensionLimit > 0) {
                        do {
                            if (source[overlapExtension] != source[overlapExtension + matchLength])
                                break;
                            overlapExtension++;
                        } while (overlapExtension < extensionLimit);
                    }
                    matchLength += overlapExtension;
                }

                /* the back extension into the literals before advance (listing 0x19C03D46 .. 0x19C03E3A) */
                if (matchLength > 2) {
                    int literalsBefore = kLongestMatch - matchLength;
                    if (literalsBefore >= advance)
                        literalsBefore = advance;
                    uint32_t candidateDistance = (position - candidate) & 0xffff;
                    int distanceRoom = static_cast<int>(candidateDistance) - matchLength;
                    int backLimit = literalsBefore < distanceRoom ? literalsBefore : distanceRoom;
                    int windowRoom = kWindowLength - static_cast<int>(candidateDistance);
                    if (windowRoom < backLimit)
                        backLimit = windowRoom;
                    int backSteps = 0;
                    for (; backSteps < backLimit; backSteps++) {
                        uint32_t before = (candidate - 1 - static_cast<uint32_t>(backSteps)) & 0xffff;
                        if (windowBytes[before] != source[-1 - backSteps])
                            break;
                    }
                    if (backSteps > 0) {
                        advance -= backSteps;
                        candidate -= static_cast<uint32_t>(backSteps);
                        matchLength += backSteps;
                        position -= static_cast<uint32_t>(backSteps);
                        current = position & 0xffff;
                        hash = HashFiveBytes(base + advance);
                        backExtended = true;
                    }
                }
            }

            /* a lazy match is saved: the new match wins when it is longer, else the saved one is taken (listing 0x19C03E3E) */
            if (lazyLength >= kLazyLengthMinimum) {
                if (matchLength <= lazyLength) {
                    /* listing 0x19C04035: the saved match is taken; the position goes back to its place */
                    position = lazyPosition;
                    const uint8_t *lazyStart = base + lazyAdvance;
                    encoder.EmitRun(base, static_cast<uint32_t>(lazyAdvance), static_cast<uint32_t>(lazyLength - 4),
                                    (lazyPosition - lazyCandidate) & 0xffff);
                    int count = lazyLength - 2;
                    if (remaining - lazyAdvance - 2 < count)
                        count = remaining - lazyAdvance - 2;
                    hash = InsertMatchHashes(head, lazyStart, count, lazyPosition, 2, lazyHash);
                    CopyIntoWindow(windowBytes, position, lazyStart, lazyLength);
                    base += lazyAdvance + lazyLength;
                } else {
                    /* listing 0x19C03ED3: the new match is longer; the saved one turns into literals */
                    EmitMatchAt(encoder, windowBytes, head, position, base, remaining, advance, matchLength, candidate, hash);
                }
                emitted = true;
                break;
            }
            if (matchLength >= kLazyLengthMinimum) {
                if (backExtended) {
                    /* listing 0x19C041F8 */
                    EmitMatchAt(encoder, windowBytes, head, position, base, remaining, advance, matchLength, candidate, hash);
                    emitted = true;
                    break;
                }
                /* listing 0x19C03E5C: save the match as the lazy one */
                lazyLength = matchLength;
                lazyCandidate = candidate;
                lazyAdvance = advance;
                lazyPosition = position;
                lazyHash = hash;
            }

            /* advance one position (listing 0x19C03E75 .. 0x19C03EC8); past the cap, the loop ends */
            if (advance + 1 > advanceLimit)
                break;
            uint8_t byteLeaving = base[advance];
            hash = RollHash(base + advance, hash);
            windowBytes[position & 0xffff] = byteLeaving;
            position += 1;
            advance += 1;
        }

        if (!emitted) {
            /* listing 0x19C0451A: the literals before advance; the rest of the window when the input ends (advance + 5 >= remaining) */
            if (lazyLength < kLazyLengthMinimum) {
                if (advance + 5 >= remaining && remaining <= kAdvanceCap) {
                    CopyIntoWindow(windowBytes, position, base + advance, remaining - advance);
                    advance = remaining;
                }
                encoder.EmitLiterals(base, static_cast<uint32_t>(advance));
                base += advance;
            } else {
                /* listing 0x19C04386 .. 0x19C04393: the saved lazy match is emitted at lazyAdvance (advance equals it here) */
                EmitMatchAt(encoder, windowBytes, head, position, base, remaining, advance, lazyLength, lazyCandidate, hash);
            }
        }
    }

    /* listing 0x19C045C6: fewer than five bytes left: the window copy and the literals, then the end */
    int remaining = static_cast<int>(end - base);
    if (remaining != 0) {
        CopyIntoWindow(windowBytes, position, base, remaining);
        encoder.EmitLiterals(base, static_cast<uint32_t>(remaining));
    }
    return encoder.Finish();
}

/* 0x19C03AD0: MapAccessCompressor::Compress (thiscall, ret 0xC) */
int32_t CC_THISCALL S4R_MapAccessCompressor_Compress(MapAccessCompressor *self, uint8_t *out, const uint8_t *in, uint32_t size)
{
    int32_t result = self->Compress(out, in, size);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace mapaccess */
} /* namespace engine */
