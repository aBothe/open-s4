#ifdef S4R_TESTS

#ifndef S4R_AI_VISITPLAN_HPP
#define S4R_AI_VISITPLAN_HPP

#include <stdint.h>

namespace game::ai {

/* the visit plan of one 0x4FFC90 trial; the scenarios are described above TestVisit4FFC90 in AIDiffVisit.cpp. */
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
