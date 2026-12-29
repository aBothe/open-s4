/* game/ai/CAIPlayerSlotTable.hpp - the AI's player slots, the static object (0x805F48 in the original): 9 slots of 0x17C bytes, each with
   a kind (0..3), a dword and four rows of 23 dwords; the slot points at the row of its kind. The defaults of the rows are
   DefaultRows(). No RTTI: the class name is a guess from its job. Rebuilt: the reset of all slots (0x50F590) and of
   one (0x50F430), the load (0x50F5B0) with the load of one slot (0x50F470), the save (0x50F630) with the save of one
   slot (0x50F540), and the initialisation of the default rows (0x50FE40, InitDefaultRows). */
#ifndef S4R_CAIPLAYERSLOTTABLE_HPP
#define S4R_CAIPLAYERSLOTTABLE_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::config { class CAIConfigIntEx; }

namespace game::ai {

class CAIPlayerSlotTable {
public:
    static constexpr int kSlotCount = 9;
    static constexpr int kRowCount = 4;
    static constexpr int kRowLength = 23;

    /* the clamp range of each column (0x5F6D48 of the original, 12 bytes per column: the source's address, min, max; every
       column has a source, ColumnObject) */
    struct ColumnRange {
        int32_t min;
        int32_t max;
    };
    static constexpr ColumnRange kColumnRanges[kRowLength] = {
        {0, 3}, {1, 600}, {1, 20}, {1, 1000}, {1, 1000}, {0, 10000},
        {0, 1000}, {0, 99}, {0, 99}, {0, 255}, {0, 2147483647}, {1, 1000},
        {0, 1000}, {0, 1000}, {0, 1000}, {0, 1000}, {1, 1000}, {0, 10000},
        {0, 2}, {0, 3600}, {0, 3600}, {1, 1}, {1, 1000},
    };

    struct Slot {
        uint32_t  kind;                         /* +0x00: 0..3, the row in use */
        uint32_t  flagBits;                       /* +0x04 */
        uint32_t *current;                      /* +0x08: rows[kind] */
        uint32_t  rows[kRowCount][kRowLength];  /* +0x0C */

        void Reset();                               /* 0x50F430 (ret 0) */
        void Load(io::stream::CMemStream &stream);  /* 0x50F470 (ret 4) */
        void Save(io::stream::CMemStream &stream);  /* 0x50F540 (ret 4) */
    };

    Slot slots[kSlotCount];

    static CAIPlayerSlotTable &Instance()
    {
        alignas(4) static uint8_t storage[kSlotCount * 0x17C]{};
        static_assert(sizeof(CAIPlayerSlotTable) == sizeof storage, "CAIPlayerSlotTable size");
        return reinterpret_cast<CAIPlayerSlotTable &>(storage);
    }

    /* the integer config object whose values fill a column (the exe's column table holds their old addresses) */
    static config::CAIConfigIntEx &ColumnObject(int column);

    /* 4 rows of 23 dwords: what a reset slot holds (0x806DA0 in the original) */
    static uint32_t *DefaultRows() { static uint32_t rows[kRowCount * kRowLength]{}; return rows; }

    void Reset();                               /* 0x50F590 (ret 0) */
    void Load(io::stream::CMemStream &stream);  /* 0x50F5B0 (ret 4) */
    void Save(io::stream::CMemStream &stream);  /* 0x50F630 (ret 4) */

    /* 0x50FE40 (ret 0): fills the default rows at 0x806DA0 from the 23 columns of the table at 0x5F6D48 (see the .cpp).
       Only CAIScripting slot 0 calls it. */
    static void InitDefaultRows();

    /* 0x507980 (stdcall, two stack arguments: the player and the kind; ret 8): SelectRow (the name is a guess). Does nothing when the
       kind is 0 or the player is not 1..8. Otherwise slots[player].kind = kind and its current row = rows[0] + 23 * kind (the
       original's +0x0C + 92 * kind bytes). No check of kind against the four rows. */
    static void SelectRow(int32_t player, uint32_t kind);
};

static_assert(offsetof(CAIPlayerSlotTable::Slot, current) == 0x08, "CAIPlayerSlotTable::Slot layout");
static_assert(offsetof(CAIPlayerSlotTable::Slot, rows) == 0x0C, "CAIPlayerSlotTable::Slot layout");
static_assert(sizeof(CAIPlayerSlotTable::Slot) == 0x17C, "CAIPlayerSlotTable::Slot layout");

/* hook entry points (CAIPlayerSlotTable.cpp) */
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotReset(CAIPlayerSlotTable::Slot *self);                                 /* 0x50F430 */
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotLoad(CAIPlayerSlotTable::Slot *self, io::stream::CMemStream *stream);  /* 0x50F470 */
void CC_THISCALL S4R_CAIPlayerSlotTable_SlotSave(CAIPlayerSlotTable::Slot *self, io::stream::CMemStream *stream);  /* 0x50F540 */
void CC_THISCALL S4R_CAIPlayerSlotTable_Reset(CAIPlayerSlotTable *self);                                           /* 0x50F590 */
void CC_THISCALL S4R_CAIPlayerSlotTable_Load(CAIPlayerSlotTable *self, io::stream::CMemStream *stream);            /* 0x50F5B0 */
void CC_THISCALL S4R_CAIPlayerSlotTable_Save(CAIPlayerSlotTable *self, io::stream::CMemStream *stream);            /* 0x50F630 */
void CC_CDECL S4R_CAIPlayerSlotTable_InitDefaultRows(void);                                                       /* 0x50FE40 */
void CC_STDCALL S4R_CAIPlayerSlotTable_SelectRow(int32_t player, uint32_t kind);                                  /* 0x507980 (stdcall, ret 8) */

}

#endif
