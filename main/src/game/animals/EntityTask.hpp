/* game/animals/EntityTask.hpp - EntityTask */
#ifndef S4R_GAME_ANIMALS_ENTITYTASK_HPP
#define S4R_GAME_ANIMALS_ENTITYTASK_HPP

#include "msvc6.h"

namespace game::animals {

/* a task of the animal (RTTI CEntityTask, vtable 0x5C3018): the payload of a ring node, from node+8. Its fields are
   those of the record the registration builds (0x416D10). */
struct EntityTask {
    void     *vtbl;     /* +0x00 */
    uint8_t   type;     /* +0x04: 0x11, 0x10, 6 or 0x1B */
    uint8_t   a5;       /* +0x05: 0 */
    uint8_t   a6;       /* +0x06: 0xFF */
    uint8_t   a7;       /* +0x07: 0xFF */
    uint8_t   value;    /* +0x08: the graphics job count of the id (0x586120), 1 for the first task */
    uint8_t   a9;       /* +0x09: 0 */
    uint16_t  w0A;      /* +0x0A: 0 */
    uint16_t  w0C;      /* +0x0C: 0 */
    uint16_t  id;       /* +0x0E: the kind or the job id */
    uint16_t  w10;      /* +0x10: 0 */
    uint16_t  w12;      /* +0x12: 0 */
    uint8_t   b14;      /* +0x14: 1 */
    uint8_t   b15;      /* +0x15: 1 */
};
static_assert(offsetof(EntityTask, type) == 0x04, "type");
static_assert(offsetof(EntityTask, value) == 0x08, "value");
static_assert(offsetof(EntityTask, id) == 0x0E, "id");
static_assert(sizeof(EntityTask) == 0x18, "task size");

} /* namespace game::animals */

/* 0x413E30 (cdecl, the destination and the source of an EntityTask): game/animals/EntityTask.cpp */
void CC_CDECL S4R_EntityTask_Copy(void *dst, const void *src);

#endif
