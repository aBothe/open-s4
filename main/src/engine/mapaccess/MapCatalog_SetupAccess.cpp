/*
 * MapCatalog_SetupAccess.cpp - the setup accessors of MapAccess.dll's catalog (engine::mapaccess::MapCatalog): the setup name
 * pointer (0x19C02C20), the setup name copy (0x19C02C70), the player cell bytes Flag1 / Flag2 (getters 0x19C02D50 / 0x19C02D70,
 * setters 0x19C02D10 / 0x19C02D30) and the shrink of the setup count (0x19C02B40).
 * Flag1(p, s) is the byte at +0x2B1 + 16 * s + 2 * p and Flag2(p, s) the byte at +0x2B0 + 16 * s + 2 * p (MapCatalog.hpp).
 */
#include "msvc6.h"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C02C70: thiscall, two arguments s, source; ret 8 */
void MapCatalog::SetSetupName(unsigned s, const char *source) { CopyStringWithNul(SetupName(s), source); }

/* 0x19C02B40: thiscall, one argument s; ret 4. The loop copies the eight words (16 bytes) of the cells of setup setupCount - 1,
   read at +0x2A2 + 16 * setupCount + 2 * k, to the cells of setup s, at +0x2B2 + 16 * s + 2 * k (k = 0..7, edx is advanced
   in the loop). Then setupCount is decremented. */
int MapCatalog::ShrinkSetups(unsigned s)
{
    if (static_cast<int32_t>(setupCount) < 2)
        return 0;
    uint8_t *object = reinterpret_cast<uint8_t *>(this);
    for (unsigned k = 0; k < 8; k++) {
        uint16_t word;
        __builtin_memcpy(&word, object + 0x2A2 + 16 * setupCount + 2 * k, 2);
        __builtin_memcpy(object + 0x2B2 + 16 * s + 2 * k, &word, 2);
    }
    setupCount = setupCount - 1;
    return 1;
}

/* 0x19C02C20 hook entry (thiscall, one argument s; ret 4): this + 33 * s */
char *CC_THISCALL S4R_MapCatalog_SetupName(MapCatalog *self, unsigned s) { return self->SetupName(s); }

/* 0x19C02C70 hook entry (thiscall, two arguments s, source; ret 8) */
void CC_THISCALL S4R_MapCatalog_SetSetupName(MapCatalog *self, unsigned s, const char *source) { self->SetSetupName(s, source); }

/* 0x19C02D50 hook entry (thiscall, two arguments p, s; ret 8): Flag1(p, s), zero-extended as the listing does */
uint32_t CC_THISCALL S4R_MapCatalog_GetFlag1(MapCatalog *self, unsigned p, unsigned s)
{
    return static_cast<uint32_t>(self->Flag1(p, s));
}

/* 0x19C02D10 hook entry (thiscall, three arguments p, s, value; ret 0xC): stores the low byte of value in Flag1(p, s) */
void CC_THISCALL S4R_MapCatalog_SetFlag1(MapCatalog *self, unsigned p, unsigned s, uint32_t value)
{
    self->Flag1(p, s) = static_cast<uint8_t>(value);
}

/* 0x19C02D70 hook entry (thiscall, two arguments p, s; ret 8): Flag2(p, s), zero-extended as the listing does */
uint32_t CC_THISCALL S4R_MapCatalog_GetFlag2(MapCatalog *self, unsigned p, unsigned s)
{
    return static_cast<uint32_t>(self->Flag2(p, s));
}

/* 0x19C02D30 hook entry (thiscall, three arguments p, s, value; ret 0xC): stores the low byte of value in Flag2(p, s) */
void CC_THISCALL S4R_MapCatalog_SetFlag2(MapCatalog *self, unsigned p, unsigned s, uint32_t value)
{
    self->Flag2(p, s) = static_cast<uint8_t>(value);
}

/* 0x19C02B40 hook entry (thiscall, one argument s; ret 4) */
int CC_THISCALL S4R_MapCatalog_ShrinkSetups(MapCatalog *self, unsigned s) { return self->ShrinkSetups(s); }

} /* namespace mapaccess */
} /* namespace engine */
