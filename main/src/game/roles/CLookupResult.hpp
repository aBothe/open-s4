/* game/roles/CLookupResult.hpp - CLookupResult (a guess, no RTTI: the 8-byte result of the settler lookup 0x4551D0): a
   found flag at +0x00 and the object pointer at +0x04 (the lookup sets the flag to 1 when the pointer is not null).
   The move 0x4580B0 (TakeFrom) copies the flag and the pointer to the destination and clears the source's flag; the
   source's pointer is kept as it is. */
#ifndef S4R_CLOOKUPRESULT_HPP
#define S4R_CLOOKUPRESULT_HPP

#include "msvc6.h"

namespace game::roles {

struct CLookupResult {
    uint8_t found;     /* +0x00: nonzero when the object pointer is set */
    uint8_t pad[3];    /* +0x01 */
    void   *object;    /* +0x04 */

    /* 0x4580B0 (thiscall, the source as the stack argument; ret 4): moves the flag and the pointer from src to this,
       and clears the flag of src */
    void TakeFrom(CLookupResult *src);
};

static_assert(sizeof(CLookupResult) == 8, "the lookup result is 8 bytes");
static_assert(offsetof(CLookupResult, object) == 0x04, "object");

}

/* the hook entry (thiscall: the destination in ecx, the source as the stack argument) */
void CC_THISCALL S4R_CLookupResult_TakeFrom(game::roles::CLookupResult *self, game::roles::CLookupResult *src);

#endif
