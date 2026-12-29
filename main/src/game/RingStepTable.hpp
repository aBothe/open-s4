/* game/RingStepTable.hpp - the words at 0x66E5B8..0x66E6EC of the exe: for each radius of the spiral of cell offsets
   (CellOffsetTable) the first and last step of its ring, two words per radius from 0x66E5B8. The readers index it at several
   byte offsets, as the original does, so it is reached by offset from 0x66E5B8. */
#ifndef S4R_GAME_RINGSTEPTABLE_HPP
#define S4R_GAME_RINGSTEPTABLE_HPP

#include <stdint.h>

namespace game {

struct RingStepTable {
    static inline uint16_t words[154] = {
        0, 0, 0, 0, 1, 6, 7, 18, 19, 36, 37, 60,
        61, 90, 91, 126, 127, 168, 175, 228, 241, 300, 301, 366,
        367, 438, 439, 516, 517, 600, 601, 690, 709, 810, 823, 930,
        931, 1044, 1045, 1164, 1165, 1290, 1291, 1422, 1447, 1590, 1597, 1746,
        1765, 1920, 1921, 2082, 2083, 2250, 2257, 2430, 2431, 2610, 2647, 2838,
        2845, 3042, 3055, 3258, 3259, 3468, 3469, 3684, 3691, 3912, 3943, 4176,
        4189, 4428, 4435, 4680, 4693, 4944, 4945, 5202, 5209, 5472, 5485, 5754,
        5797, 6078, 6091, 6378, 6385, 6678, 6691, 6990, 7003, 7308, 7315, 7626,
        7651, 7974, 8005, 8334, 8347, 8682, 8689, 9030, 9043, 9390, 9397, 9750,
        9757, 10116, 10165, 10536, 10555, 10932, 10957, 11340, 11353, 11742, 11749, 12144,
        12157, 12558, 12601, 13014, 13033, 13452, 13471, 13896, 13915, 14346, 14365, 14802,
        14815, 15258, 15271, 15720, 15775, 16236, 16255, 16722, 16747, 17220, 17239, 17718,
        17731, 18216, 18223, 18714, 18757, 19260, 19297, 19806, 19825, 19824,
    };

    /* the address of the byte `offset` of the table (offset 0 is the exe's 0x66E5B8) */
    static uintptr_t Bytes(uint32_t offset) { return reinterpret_cast<uintptr_t>(words) + offset; }
};

}

#endif
