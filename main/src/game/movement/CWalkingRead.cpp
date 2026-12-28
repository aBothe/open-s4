/* CWalkingRead.cpp - CWalking::ReadFromStream (0x525890, cdecl, one argument: the stream; the caller pops it; returns the
 * walker or NULL). The name is a guess: the walker object read from a save, the reverse of the writer of MovingEntity.
 *
 * Order of the original (every read is a member operator>> of basic_istream, through the import slots):
 *   1. an int, read and never used;
 *   2. a short that must be 1, else the invalid-map exception is thrown (the exception object is built by 0x404200,
 *      which stores only its vtable 0x5C1B88; the throw info is CBBException's 0x60C650);
 *   3. a short kind (default -1) and an int argument (default -1); the walker is CWalking::Create(kind, arg & 0xF).
 *      When the factory returns NULL, nothing more is read and NULL is returned.
 *   4. the full int argument becomes the flags at +0x30 (stateFlags), then the reads of +0x08, +0x0C, +0x10, +0x14,
 *      +0x18, +0x1C, +0x20, +0x24, +0x28, +0x2C, +0x34, +0x38, +0x3C, +0x40 and +0x44 as ints, and one more int that is
 *      read and dropped.
 * The original's SEH frame is not reproduced: nothing between the walker's creation and its return can throw except the
 * stream reads, and a failed read leaves the walker unused (the original has the same frame of the caller).
 */
#include "s4.h"
#include "game/movement/CWalking.hpp"
#include "game/EntityConstants.hpp"
#include "engine/bbsupport/CBBException.hpp"
#include "msvc6_stream.h"

namespace game {
namespace movement {

/* 0x525890 (cdecl, one argument: the stream; the caller pops it): see the file comment. */
CWalking *CWalking::ReadFromStream(msvc6::IStream &in)
{
    int32_t ignored = 0;
    in >> &ignored;

    int16_t version = 1;
    in >> &version;
    if (version != 1) {
        /* the invalid-map exception, built as the original's 0x404200 does (its vtable only) */
        struct {
            void *vtbl;
        } exception = {INVALID_MAP_EXCEPTION_VTBL};
        CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
    }

    int16_t kind = -1;
    in >> &kind;
    int32_t arg = -1;
    in >> &arg;

    CWalking *const walker = Create(static_cast<int>(kind), arg & 0xF);
    if (walker == nullptr)
        return nullptr;

    /* the full argument is kept as the walker's flags (+0x30); Create took its low nibble */
    walker->stateFlags = arg;

    int32_t value = 0;
    in >> &value;
    walker->SetState(value);                           /* +0x08: id, flag and pad0B */
    in >> &value;
    walker->direction = value;                         /* +0x0C */
    in >> &value;
    walker->goal = game::map::MapPosition(value);      /* +0x10 */
    in >> &value;
    walker->goal14 = game::map::MapPosition(value);    /* +0x14 */
    in >> &value;
    walker->pos = game::map::MapPosition(value);       /* +0x18 */
    in >> &value;
    walker->scanTargetValue = value;                   /* +0x1C */
    in >> &value;
    walker->cell20 = value;                            /* +0x20 */
    in >> &value;
    walker->stepCount = value;                         /* +0x24 */
    in >> &value;
    walker->waypoint = game::map::MapPosition(value);  /* +0x28 */
    in >> &value;
    walker->nextPos = game::map::MapPosition(value);   /* +0x2C */
    in >> &value;
    walker->arg = value;                               /* +0x34 */
    in >> &value;
    walker->shipCounter = value;                       /* +0x38 */
    in >> &value;
    walker->word3C = value;                            /* +0x3C */
    in >> &value;
    walker->word40 = value;                            /* +0x40 */
    in >> &value;
    walker->jobSpreadPosition = value;                            /* +0x44 */
    in >> &value;                                      /* read and dropped by the original */

    return walker;
}

}
}

/* the hook entry of 0x525890 (cdecl, one argument; the caller pops it) */
game::movement::CWalking *CC_CDECL S4R_CWalking_ReadFromStream(msvc6::IStream *stream)
{
    game::movement::CWalking *const result = game::movement::CWalking::ReadFromStream(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
