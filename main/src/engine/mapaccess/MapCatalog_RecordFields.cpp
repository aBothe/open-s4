/*
 * MapCatalog_RecordFields.cpp - the three record field setters of MapCatalog (engine::mapaccess::MapCatalog): each stores one
 * dword of records[k]. Listings 0x19C02CF0 (+0x00, a), 0x19C02CB0 (+0x04, b) and 0x19C02CD0 (+0x08, c). The original computes
 * this + 0x11D + 45 * k + field with no range check on k; RecordAt keeps that.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C02CF0: thiscall, two arguments k, value; ret 8 */
void CC_THISCALL S4R_MapCatalog_SetRecordA(MapCatalog *self, unsigned k, uint32_t value)
{
    self->RecordAt(k).a = value;
    S4R_NO_TAIL_JUMP();
}

/* 0x19C02CB0: thiscall, two arguments k, value; ret 8 */
void CC_THISCALL S4R_MapCatalog_SetRecordB(MapCatalog *self, unsigned k, uint32_t value)
{
    self->RecordAt(k).b = value;
    S4R_NO_TAIL_JUMP();
}

/* 0x19C02CD0: thiscall, two arguments k, value; ret 8 */
void CC_THISCALL S4R_MapCatalog_SetRecordC(MapCatalog *self, unsigned k, uint32_t value)
{
    self->RecordAt(k).c = value;
    S4R_NO_TAIL_JUMP();
}

} /* namespace mapaccess */
} /* namespace engine */
