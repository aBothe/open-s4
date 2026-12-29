/* game/ai/taskforce/CAITaskForceGlobals.hpp - the globals of the list of all task forces (0x807070 to 0x807277 in the
 * original), which CAITaskForce::Reset clears as one block. */
#ifndef S4R_CAITASKFORCEGLOBALS_HPP
#define S4R_CAITASKFORCEGLOBALS_HPP

#include <stddef.h>
#include <stdint.h>

namespace game::ai::taskforce {

class CAITaskForce;

struct CAITaskForceGlobals {
    static constexpr uint32_t kTableCount = 0x7E;

    int32_t       count;
    int32_t       stepPhase;
    CAITaskForce *head;
    CAITaskForce *tail;             /* also the cursor of the step */
    uint32_t      table[kTableCount]; /* 14 dwords per row, read only; meaning not known */

    static CAITaskForceGlobals &Instance() { static CAITaskForceGlobals globals{}; return globals; }
};

static_assert(sizeof(CAITaskForceGlobals) == 0x82 * 4, "CAITaskForceGlobals size");

}

#endif
