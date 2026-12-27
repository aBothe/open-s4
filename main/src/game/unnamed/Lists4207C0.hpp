/* game/unnamed/Lists4207C0.hpp - the seven lists that 0x4207C0 releases (thiscall, no arguments; ret 0; an EH frame with three unwind
   states, which release the EcoVectors +0x2C0, +0x2D0 and +0x2E0 in that order). The original has no RTTI for the owner: the name is
   the address, and the lists are a guess from the body. Layout from +0x2C0 to +0x350 as the body uses it; the bytes before +0x2C0
   are not known and are not declared. The four EcoVectors (begin at +4) are released by EcoVector::ReleaseStorage (0x423910, the
   same code as 0x417DB0); the five DwordStorage triples (begin at +0) by their own release. */
#ifndef S4R_GAME_UNNAMED_LISTS4207C0_HPP
#define S4R_GAME_UNNAMED_LISTS4207C0_HPP

#include "msvc6.h"
#include "game/ecosector/EcoVector.hpp"

namespace game::unnamed {

struct Lists4207C0 {
    /* a vector triple with the begin at +0 (no tag word): begin, end and the storage end */
    struct DwordStorage {
        uint32_t begin;     /* +0 */
        uint32_t end;       /* +4 */
        uint32_t capacity;  /* +8 */

        /* the storage is freed (operator delete of begin, also when null) and the three words are zeroed; the original's inline
           steps of 0x4207C0 for each triple */
        void ReleaseStorage();
    };

    uint8_t                          unknownBeforeTwoC0[0x2C0];
    game::ecosector::EcoVector       vectorTwoC0;   /* +0x2C0 */
    game::ecosector::EcoVector       vectorTwoD0;   /* +0x2D0 */
    game::ecosector::EcoVector       vectorTwoE0;   /* +0x2E0 */
    game::ecosector::EcoVector       vectorTwoF0;   /* +0x2F0 */
    uint8_t                          gapBeforeStorage304[4];
    DwordStorage                     storage304;    /* +0x304 */
    uint8_t                          gapBeforeStorage314[4];
    DwordStorage                     storage314;    /* +0x314 */
    uint8_t                          gapBeforeStorage324[4];
    DwordStorage                     storage324;    /* +0x324 */
    uint8_t                          gapBeforeStorage334[4];
    DwordStorage                     storage334;    /* +0x334 */
    uint8_t                          gapBeforeStorage344[4];
    DwordStorage                     storage344;    /* +0x344 */

    /* 0x4207C0 (thiscall, no arguments; ret 0): releases the storages from +0x344 down to +0x304, the EcoVectors +0x2F0, +0x2E0,
       +0x2D0, then +0x2C0 (the try state of the original is the index of the list still to be released on an exception) */
    void Release();
};

static_assert(offsetof(Lists4207C0, vectorTwoC0) == 0x2C0, "Lists4207C0::vectorTwoC0");
static_assert(offsetof(Lists4207C0, vectorTwoD0) == 0x2D0, "Lists4207C0::vectorTwoD0");
static_assert(offsetof(Lists4207C0, vectorTwoE0) == 0x2E0, "Lists4207C0::vectorTwoE0");
static_assert(offsetof(Lists4207C0, vectorTwoF0) == 0x2F0, "Lists4207C0::vectorTwoF0");
static_assert(offsetof(Lists4207C0, storage304) == 0x304, "Lists4207C0::storage304");
static_assert(offsetof(Lists4207C0, storage314) == 0x314, "Lists4207C0::storage314");
static_assert(offsetof(Lists4207C0, storage324) == 0x324, "Lists4207C0::storage324");
static_assert(offsetof(Lists4207C0, storage334) == 0x334, "Lists4207C0::storage334");
static_assert(offsetof(Lists4207C0, storage344) == 0x344, "Lists4207C0::storage344");
static_assert(sizeof(Lists4207C0::DwordStorage) == 0x0C, "Lists4207C0::DwordStorage is three dwords");

} /* namespace game::unnamed */

/* the hook entry: 0x4207C0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_Lists4207C0_Release(game::unnamed::Lists4207C0 *self);

#endif
