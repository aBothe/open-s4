/*
 * MapCatalog_RecordAccess.cpp - the record accessors of MapAccess.dll's catalog (engine::mapaccess::MapCatalog): the three dword
 * getters (0x19C02BA0 a, 0x19C02BC0 b, 0x19C02BE0 c), the name pointer (0x19C02C00) and the name copy (0x19C02C30).
 * Names are the listings' own: "record k" is records[k] (slot k, 45 bytes at +0x11D + 45 * k), the name guesses are none here.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C02BA0: thiscall, one argument k; ret 4 */
uint32_t MapCatalog::RecordA(unsigned k) const { return records[k].a; }

/* 0x19C02BC0: thiscall, one argument k; ret 4 */
uint32_t MapCatalog::RecordB(unsigned k) const { return records[k].b; }

/* 0x19C02BE0: thiscall, one argument k; ret 4 */
uint32_t MapCatalog::RecordC(unsigned k) const { return records[k].c; }

/* 0x19C02C00: thiscall, one argument k; ret 4 (returns this + 45 * k + 0x129, the name of the record) */
char *MapCatalog::RecordName(unsigned k) { return records[k].name; }

/* 0x19C02C30: thiscall, two arguments k, source; ret 8 */
void MapCatalog::SetRecordName(unsigned k, const char *source) { CopyStringWithNul(records[k].name, source); }

/* the listing: strlen to the NUL (repne scasb), then rep movsd for the count / 4 dwords and rep movsb for the rest.
   The forward dword copy is kept, so an overlapping source sees the same bytes as in the original. */
void MapCatalog::CopyStringWithNul(char *destination, const char *source)
{
    const uint8_t *from = reinterpret_cast<const uint8_t *>(source);
    uint8_t *to = reinterpret_cast<uint8_t *>(destination);
    unsigned byteCount = 1;
    while (from[byteCount - 1] != 0)
        ++byteCount;
    const unsigned dwordCount = byteCount >> 2;
    for (unsigned i = 0; i < dwordCount; ++i) {
        uint32_t value;
        __builtin_memcpy(&value, from + 4 * i, 4);
        __builtin_memcpy(to + 4 * i, &value, 4);
    }
    for (unsigned i = 4 * dwordCount; i < byteCount; ++i)
        to[i] = from[i];
}

/* 0x19C02BA0 hook entry (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordA(MapCatalog *self, unsigned k) { return self->RecordA(k); }

/* 0x19C02BC0 hook entry (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordB(MapCatalog *self, unsigned k) { return self->RecordB(k); }

/* 0x19C02BE0 hook entry (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordC(MapCatalog *self, unsigned k) { return self->RecordC(k); }

/* 0x19C02C00 hook entry (thiscall, ret 4) */
char *CC_THISCALL S4R_MapCatalog_RecordName(MapCatalog *self, unsigned k) { return self->RecordName(k); }

/* 0x19C02C30 hook entry (thiscall, two arguments k, source; ret 8) */
void CC_THISCALL S4R_MapCatalog_SetRecordName(MapCatalog *self, unsigned k, const char *source) { self->SetRecordName(k, source); }

} /* namespace mapaccess */
} /* namespace engine */
