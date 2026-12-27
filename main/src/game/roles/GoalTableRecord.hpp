/* game/roles/GoalTableRecord.hpp - the 0x18-byte value that the goal table's constructor (0x473030) inserts into a list of its
   entries (0x447470 copies it into a new node). The vptr 0x005C3018 is stored at +0 by the original in every record; the class
   it belongs to has no name here. Two kinds are built by the constructor: the table records (from the GfxManager lookups) and
   the job records (from JobInfo.xml). The fields are named by their use in the job record; the table records use the same bytes
   with the values noted in GoalTable_Construct.cpp. */
#ifndef S4R_GOALTABLERECORD_HPP
#define S4R_GOALTABLERECORD_HPP

#include "msvc6.h"

namespace game::roles {

struct GoalTableRecord {
    uint32_t vtable;      /* +0x00: 0x005C3018 */
    uint8_t  task;        /* +0x04: the low byte of the 'task' name value (the job record) or 0x11 / 0x0A / 0x18 (table records) */
    uint8_t  entity;      /* +0x05: the 'entity' value (job) or 0 (table records) */
    uint8_t  direction;   /* +0x06: the 'dir' value (job) or 0xFF / 1 (table records) */
    uint8_t  duration;    /* +0x07: the 'duration' value, or the result of GfxManager's second lookup when that is 0 (job) */
    uint8_t  reserved08;  /* +0x08: the result byte of the GfxManager lookup (job and table records) */
    uint8_t  trigger;     /* +0x09: the low byte of the 'trigger' name value (job) or 0 (table records) */
    uint16_t x;           /* +0x0A: the 'x' value (job) or 0 (table records) */
    uint16_t y;           /* +0x0C: the 'y' value (job) or 0 (table records) */
    uint16_t jobPart;     /* +0x0E: the 'jobPart' value (job) or the lookup word (table records) */
    uint16_t word10;      /* +0x10: 0 */
    uint16_t word12;      /* +0x12: 0 */
    uint8_t  visible;     /* +0x14: 'visible' != 0 (job) or 1 (table records) */
    uint8_t  forward;     /* +0x15: 'forward' != 0 (job) or 1 / 0 (table records) */
    uint8_t  pad16[2];    /* +0x16: not written by the original */
};

static_assert(sizeof(GoalTableRecord) == 0x18, "GoalTableRecord is 0x18 bytes");
static_assert(offsetof(GoalTableRecord, vtable) == 0x00, "GoalTableRecord::vtable");
static_assert(offsetof(GoalTableRecord, task) == 0x04, "GoalTableRecord::task");
static_assert(offsetof(GoalTableRecord, x) == 0x0A, "GoalTableRecord::x");
static_assert(offsetof(GoalTableRecord, jobPart) == 0x0E, "GoalTableRecord::jobPart");
static_assert(offsetof(GoalTableRecord, visible) == 0x14, "GoalTableRecord::visible");

} /* namespace game::roles */

#endif
