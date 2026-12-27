/* game/unnamed/Request4A5400.hpp - the record that 0x4A5400 reads (thiscall, no arguments; ret 0; an EH frame with one unwind
   action). The original has no RTTI for it: the name is the address, and the meaning is a guess from the body. The body takes
   a settler (the target object of the id at +0x0C, low word) and, when its cell still names it and its serial is the record's
   serial (+0x10), releases it, adds a settler for the player of the object of the id at +0x02 on the target's cell, and posts a
   CEntityEvent to the flying entity of the id at +0x0E (high word; 0 for none). Behaviour is in Request4A5400.cpp. */
#ifndef S4R_GAME_UNNAMED_REQUEST4A5400_HPP
#define S4R_GAME_UNNAMED_REQUEST4A5400_HPP

#include "msvc6.h"

namespace game::unnamed {

struct Request4A5400 {
    uint8_t  pad00[2];        /* +0x00: not read */
    uint16_t playerSourceId;  /* +0x02: the id of the object whose owner player becomes the new settler's player */
    uint8_t  pad04[8];        /* +0x04: not read */
    uint16_t targetId;        /* +0x0C: the low word of the packed pair: the target settler's id */
    uint16_t flyingEntityId;  /* +0x0E: the high word: the flying entity to notify; 0 for none */
    int32_t  serial;          /* +0x10: must equal the target's serial (ObjectBase::serial) */

    /* 0x4A5400 (thiscall, no arguments; ret 0): see the header and Request4A5400.cpp */
    void Run();
};

static_assert(offsetof(Request4A5400, playerSourceId) == 0x02, "Request4A5400::playerSourceId");
static_assert(offsetof(Request4A5400, targetId) == 0x0C, "Request4A5400::targetId");
static_assert(offsetof(Request4A5400, flyingEntityId) == 0x0E, "Request4A5400::flyingEntityId");
static_assert(offsetof(Request4A5400, serial) == 0x10, "Request4A5400::serial");

} /* namespace game::unnamed */

/* the hook entry: 0x4A5400 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_Request4A5400_Run(game::unnamed::Request4A5400 *self);

#endif
