/* game/RecordListRelease.cpp - 0x462CA0 (see the header). The one caller is at 0x4629BA, a thiscall on the same object with ecx
   set again after the call, so the value the original leaves in ecx is not read. */
#include "msvc6.h"
#include "game/RecordListRelease.hpp"
#include "game/CMapObjectMgr.hpp"

namespace game {

/* 0x462CA0 (thiscall, no arguments; ret 0) */
void ReleaseFlaggedRecords(void *self)
{
    uint8_t *o = static_cast<uint8_t *>(self);

    for (uint32_t i = 0;; ++i) {
        uint8_t *begin = *reinterpret_cast<uint8_t **>(o + 0xB4);
        if (!begin)
            break;
        uint8_t *end = *reinterpret_cast<uint8_t **>(o + 0xB8);
        int32_t count = (int32_t)(end - begin) >> 4;     /* sar: the records between begin and end */
        if (i >= (uint32_t)count)
            break;

        uint8_t *rec = begin + i * 0x10;
        if (rec[4] != 0) {
            /* CMapObjectMgr::ReleaseId (0x455550): the manager is the global one, the ecx of the call is not used */
            uint32_t id = *reinterpret_cast<uint32_t *>(rec + 8);
            game::simulation::CMapObjectMgr::ReleaseId(static_cast<int>(id));
        }
    }

    /* end := begin (the list is emptied) */
    *reinterpret_cast<uint8_t **>(o + 0xB8) = *reinterpret_cast<uint8_t **>(o + 0xB4);
}

}

void CC_THISCALL S4R_ReleaseFlaggedRecords(void *self)
{
    game::ReleaseFlaggedRecords(self);
}
