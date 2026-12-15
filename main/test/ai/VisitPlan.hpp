#ifdef S4R_TESTS

#ifndef S4R_AI_VISITPLAN_HPP
#define S4R_AI_VISITPLAN_HPP

#include <stdint.h>

namespace game::ai {

/* 0x4FFC90 (stdcall, ret 8): the visit of one cell by packed position (x low word, y high word). Ten scenarios cycle through the
 * 200 trials: 0 position outside the area; 1 unflagged cell, no marked neighbour; 2 unflagged cell, marked neighbour (flag test
 * on the cell itself); 3 flagged cell with a word; 4 unflagged, marked neighbour above; 5 unflagged, marked neighbour below;
 * 6 unflagged, no cell word (the append 0x500180 sets the word to the new record, and the visit goes on to the neighbour branch); 7 unflagged, record value nonzero; 8 unflagged, no marks, table entry zero;
 * 9 unflagged, no marks, table entry nonzero. Both runs build identical state (the same plan), the rebuilt call runs first and the
 * original second, and every observable part of the state is compared: the head bytes, the +0x28 and +0x2084 tables, the records
 * (6 bytes each), and the id, second, search and cell vectors. The effect of each call is counted per kind. */
struct VisitPlan {
    uint32_t packed;
    uint8_t cell[18][18][5];   /* +0x20, +0x21, +0x22, +0x23, +0x27 of the global cell records at 0x7DB3A8 */
    uint16_t word[18][18];     /* the cell words of the table at +0x28 (stored at (y << 6) + x) */
    uint32_t recN;
    uint64_t rec[4];           /* the records at +0x2028: key in the low dword, value in the high dword */
    uint32_t idsN, ids[4], searchN, search[4], cellsN, cells[4];
    uint32_t second[4];
    uint16_t table[4096];      /* the table at +0x2084 */
};

} /* namespace game::ai */

#endif
#endif
