/* game/ai/CAIAreaTable.hpp - the static object of the AI at 0x7D8C90: the highest used index, 16 entries of three dwords
   and a block of 0x240 bytes. No RTTI: the class name and the word "area" are a guess. An entry is in use when its third
   dword is above 0 (0x50ACF0). Rebuilt: the reset (0x50AC10), the load (0x50AC50) with the load of one entry (0x50AB20),
   the save (0x50ACA0) with the save of one entry (0x50AB50), the recount (0x50ACF0), the clear of one entry (0x50ABD0) and
   the setter (0x50AB80). The clear of the block (0x50AC30) is in CursorEntryTails_Sweep10.cpp. */
#ifndef S4R_CAIAREATABLE_HPP
#define S4R_CAIAREATABLE_HPP

#include "game/ai/AIEvaluationState.hpp"
#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai {

class CAIAreaTable {
public:
    struct Entry {
        uint32_t a;     /* +0x00 */
        uint32_t b;     /* +0x04 */
        int32_t  used;  /* +0x08: the entry is in use when this is above 0 */

        void Load(io::stream::CMemStream &stream);  /* 0x50AB20 (ret 4) */
        void Save(io::stream::CMemStream &stream);  /* 0x50AB50 (ret 4) */
    };

    static constexpr int kEntryCount = 16;

    int32_t highest;               /* +0x00: the highest index >= 1 of an entry in use, or 0 */
    Entry   entries[kEntryCount];  /* +0x04 */
    uint8_t block[0x240];          /* +0xC4: saved and loaded as bytes */

    static CAIAreaTable &Instance() { return reinterpret_cast<CAIAreaTable &>(AIEvaluationState::Instance().area); }

    void Reset();                               /* 0x50AC10 (ret 0); the block is left alone */
    void Load(io::stream::CMemStream &stream);  /* 0x50AC50 (ret 4) */
    void Save(io::stream::CMemStream &stream);  /* 0x50ACA0 (ret 4) */
    void Recount();                             /* 0x50ACF0 (ret 0) */
    void ClearEntry(uint32_t index);            /* 0x50ABD0 (ret 4): empties entries[index] for index 1..15, other values do nothing;
                                                   the highest index is counted again when it was that entry */
    /* 0x50AB80 (thiscall, four arguments; ret 0x10): used above 0 stores (a, b, used) in entries[index] for index 1..15 and
       raises highest to index when it is above it; used 0 or less calls ClearEntry(index) instead; other indexes change
       nothing. The original's eax (the old highest on the store path) is not reproduced: no original code reads it now. */
    void SetEntry(uint32_t index, uint32_t a, uint32_t b, int32_t used);
};

static_assert(sizeof(CAIAreaTable::Entry) == 0x0C, "CAIAreaTable::Entry layout");
static_assert(offsetof(CAIAreaTable, entries) == 0x04, "CAIAreaTable layout");
static_assert(offsetof(CAIAreaTable, block) == 0xC4, "CAIAreaTable layout");

/* hook entry points (CAIAreaTable.cpp) */
void CC_THISCALL S4R_CAIAreaTable_EntryLoad(CAIAreaTable::Entry *self, io::stream::CMemStream *stream);  /* 0x50AB20 */
void CC_THISCALL S4R_CAIAreaTable_EntrySave(CAIAreaTable::Entry *self, io::stream::CMemStream *stream);  /* 0x50AB50 */
void CC_THISCALL S4R_CAIAreaTable_Reset(CAIAreaTable *self);                                             /* 0x50AC10 */
void CC_THISCALL S4R_CAIAreaTable_Load(CAIAreaTable *self, io::stream::CMemStream *stream);              /* 0x50AC50 */
void CC_THISCALL S4R_CAIAreaTable_Save(CAIAreaTable *self, io::stream::CMemStream *stream);              /* 0x50ACA0 */
void CC_THISCALL S4R_CAIAreaTable_Recount(CAIAreaTable *self);                                           /* 0x50ACF0 */
void CC_THISCALL S4R_CAIAreaTable_ClearEntry(CAIAreaTable *self, uint32_t index);                        /* 0x50ABD0 */
void CC_THISCALL S4R_CAIAreaTable_SetEntry(CAIAreaTable *self, uint32_t index, uint32_t a, uint32_t b, int32_t used); /* 0x50AB80 */

}

#endif
