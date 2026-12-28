/*
 * MapGenRandomSource.cpp - the random table of MapGenerator.dll (see MapGenRandomSource.hpp).
 */
#include "msvc6.h"
#include "engine/mapgenerator/MapGenRandomSource.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A807C90 (thiscall, ret 0):
 *   xor eax,eax; mov [ecx+0x7D00],eax; mov [ecx+0x7D04],eax; ret */
void MapGenRandomSource::Reset()
{
    position = 0;
    phase = 0;
}

/* 0x1A807CA0 (thiscall, ret 0):
 *   mov eax,[ecx+0x7D04]; test eax,eax; je L1;
 *   mov edx,[ecx+0x7D00]; mov [ecx+0x7D04],0; movsx eax,word [ecx+edx*4+2]; inc edx; mov [ecx+0x7D00],edx; ret
 * L1: mov eax,[ecx+0x7D00]; mov [ecx+0x7D04],1; movsx eax,word [ecx+eax*4]; ret
 * Verified: the position is not wrapped or bounded, only the entry index is scaled by 4. */
int32_t MapGenRandomSource::NextValue()
{
    if (phase != 0) {
        const int32_t current = position;
        phase = 0;
        const int32_t value = entries[current].high;
        position = current + 1;
        return value;
    }
    phase = 1;
    return entries[position].low;
}

/* 0x1A807A30 (thiscall, ret 0, returns this; the frame is 0x5DC0 bytes = 2000 records of 12 bytes):
 *   Reset(); entries[0] = {0, 0}; b = 1; c = 0; i = 0;
 *   loop: record[i] = { 2500*(2b-c)^2 + 7569*c^2, b, c }; i++; c++; if (c == b) { b++; c = 0; }   until i == 2000
 *   i = 1; loop (outer): min = 0x7FFFFFFF; b = 0;
 *     inner: for j in 0..1999: if (record[j].distance < min) { min = distance; c = j }   (strict <, first minimum)
 *     record[c].distance = 0x7FFFFFFF; pickB = record[c].b; pickC = record[c].c;
 *     six entries from i: {b, c}, {b-c, b}, {-c, b-c}, {-b, -c}, {c-b, -b}, {c, c-b} (low word, high word), i += 6
 *   until i >= 7995.
 * The stored words are 16-bit, the same as the original's word moves. */
MapGenRandomSource *MapGenRandomSource::Build()
{
    struct Record {
        int32_t distance;
        int32_t b;
        int32_t c;
    };
    Record records[2000];

    Reset();
    entries[0].low = 0;
    entries[0].high = 0;
    genB = 1;
    fillIndex = 0;
    genC = 0;
    do {
        const int32_t c = genC;
        const int32_t b = genB;
        const int32_t i = fillIndex;
        const uint32_t twoBMinusC = static_cast<uint32_t>(2 * b - c);
        const uint32_t uc = static_cast<uint32_t>(c);
        records[i].distance = static_cast<int32_t>(2500u * twoBMinusC * twoBMinusC + 7569u * uc * uc);
        records[i].b = b;
        records[i].c = c;
        fillIndex = i + 1;
        genC = c + 1;
        if (genC == b) {
            genB = b + 1;
            genC = 0;
        }
    } while (fillIndex != 2000);

    fillIndex = 1;
    do {
        bestDistance = 0x7FFFFFFF;
        genB = 0;
        do {
            const int32_t j = genB;
            if (records[j].distance < bestDistance) {
                bestDistance = records[j].distance;
                genC = j;
            }
            genB = j + 1;
        } while (genB != 2000);

        const int32_t m = genC;
        records[m].distance = 0x7FFFFFFF;
        pickB = records[m].b;
        pickC = records[m].c;

        const int32_t i = fillIndex;
        const int16_t b = static_cast<int16_t>(pickB);
        const int16_t c = static_cast<int16_t>(pickC);
        entries[i].low = b;
        entries[i].high = c;
        entries[i + 1].low = static_cast<int16_t>(b - c);
        entries[i + 1].high = b;
        entries[i + 2].low = static_cast<int16_t>(-c);
        entries[i + 2].high = static_cast<int16_t>(b - c);
        entries[i + 3].low = static_cast<int16_t>(-b);
        entries[i + 3].high = static_cast<int16_t>(-c);
        entries[i + 4].low = static_cast<int16_t>(c - b);
        entries[i + 4].high = static_cast<int16_t>(-b);
        entries[i + 5].low = c;
        entries[i + 5].high = static_cast<int16_t>(c - b);
        fillIndex = i + 6;
    } while (fillIndex < 7995);

    return this;
}

/* 0x1A8075D0 (cdecl, ret 0): the original is jmp 0x1A8075E0 = mov ecx,0x1A809080; jmp 0x1A807A30 */
MapGenRandomSource *MapGenRandomSource::BuildGlobalTable()
{
    return Global().Build();
}

/* ---- thunks: original calling convention and ret N ---- */

void CC_THISCALL MapGenHook_MapGenRandomSource_Reset(MapGenRandomSource *self) { self->Reset(); }
int32_t CC_THISCALL MapGenHook_MapGenRandomSource_NextValue(MapGenRandomSource *self) { return self->NextValue(); }
MapGenRandomSource *CC_THISCALL MapGenHook_MapGenRandomSource_Build(MapGenRandomSource *self) { return self->Build(); }
MapGenRandomSource *CC_CDECL MapGenHook_MapGenRandomSource_BuildGlobalTable() { return MapGenRandomSource::BuildGlobalTable(); }

} /* namespace mapgenerator */
} /* namespace engine */
