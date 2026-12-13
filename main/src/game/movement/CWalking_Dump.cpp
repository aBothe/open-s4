/*
 * game/movement/CWalking_Dump.cpp - the walkers' debug dump: CWalkingBase slot 0 (0x525A00, thiscall, one argument: the
 * stream; ret 4), the same function in all five vtables.
 *
 * The output is one line of numbers. Each item is written as a space, the value, and a space (the original's order:
 * the space the value's own write follows, then the value, then the space pushed before it). Items, in order:
 *   1. the int 0x376E99C8 (a literal of the original; its meaning is not known)
 *   2. the short 1 (a literal)
 *   3. the walker's kind: virtual slot 15 (Kind), written as a short
 *   4. the state flags +0x30, the state dword +0x08 (id, flag, pad0B), the dword +0x0C (word0C, pad0E),
 *      the goal +0x10, the dword +0x14, the position +0x18, the links dword +0x1C (prevId, nextId),
 *      the cell +0x20, the step count +0x24, the waypoint +0x28, the next position +0x2C, the arg +0x34,
 *      the ship counter +0x38, the words +0x3C and +0x40, word44 +0x44
 *   5. the int 0x66ED0BD9 (a literal of the original, written as a signed int)
 */
#include "s4.h"
#include "msvc6_stream.h"
#include "game/movement/CWalking.hpp"

namespace game {
namespace movement {

/* the two literals the original writes as ints; the dump's markers (their meaning is not known) */
#define WALK_DUMP_MARKER_FIRST 0x376E99C8u
#define WALK_DUMP_MARKER_LAST  0x66ED0BD9u

/* the kind of the walker: virtual slot 15 (thiscall, no argument, ret 0) */
static int VCallKind(CWalking *w)
{
    return ((int (CC_THISCALL *)(void *))VFUNC(w, 15))(w);
}

/* 0x525A00 (thiscall, one argument: the stream; ret 4; slot 0 of all five vtables): the dump, see the file's comment */
void CWalking::Dump(msvc6::OStream &os)
{
    /* the dword at +0x08: id (low word), flag (third byte), pad0B (fourth byte) */
    uint32_t stateDword = (uint32_t)id | ((uint32_t)flag << 16) | ((uint32_t)pad0B << 24);
    /* the dword at +0x0C: word0C and the two bytes of pad0E */
    uint8_t *p0E = (uint8_t *)this + 0x0E;
    uint32_t word0CDword = (uint32_t)word0C | ((uint32_t)p0E[0] << 16) | ((uint32_t)p0E[1] << 24);
    /* the dword at +0x1C: prevId (low word), nextId (high word) */
    uint32_t linksDword = (uint32_t)prevId | ((uint32_t)nextId << 16);

    os << ' ' << (int)WALK_DUMP_MARKER_FIRST << ' ';
    os << ' ' << (short)1 << ' ';
    os << ' ' << (short)VCallKind(this) << ' ';
    os << ' ' << (int)stateFlags << ' ';
    os << ' ' << (int)stateDword << ' ';
    os << ' ' << (int)word0CDword << ' ';
    os << ' ' << goal << ' ';
    os << ' ' << static_cast<int>(goal14) << ' ';
    os << ' ' << pos << ' ';
    os << ' ' << (int)linksDword << ' ';
    os << ' ' << cell20 << ' ';
    os << ' ' << stepCount << ' ';
    os << ' ' << waypoint << ' ';
    os << ' ' << nextPos << ' ';
    os << ' ' << arg << ' ';
    os << ' ' << shipCounter << ' ';
    os << ' ' << word3C << ' ';
    os << ' ' << word40 << ' ';
    os << ' ' << word44 << ' ';
    os << ' ' << (int)WALK_DUMP_MARKER_LAST << ' ';
}

}
}

CC_THISCALL void S4R_CWalkingBase_Dump(game::movement::CWalking *self, msvc6::OStream *os)
{
    self->Dump(*os);
}
