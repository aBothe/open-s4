/* game/animals/CAnimal.hpp - the animal object (RTTI CAnimal, vtable 0x5C2F90), 0xAC bytes from the animal pool.
   Its base is the moving entity (game/MovingEntity.hpp). Only the fields the constructor writes are named; see s4.h. */
#ifndef S4R_CANIMAL_HPP
#define S4R_CANIMAL_HPP

#include "msvc6.h"
#include "game/MovingEntity.hpp"

namespace game {
namespace animals {

/* a node of the animal's ring list (0x20 bytes from the pool-less allocator; the first two dwords link it) */
struct RingNode {
    RingNode *next;   /* +0x00 */
    RingNode *prev;   /* +0x04 */
    uint8_t   pad[0x20 - 8];
};

class CAnimal : public MovingEntity {
public:
    /* 0x413310 (thiscall, four arguments: x, y, the kind's index, the object id) */
    CAnimal *Construct(int x, int y, int kind, int id);

    void     *field58;    /* +0x58: this + 0x64 (set by the land animal constructor) */
    int       field5C;    /* +0x5C */
    int       field60;    /* +0x60: 0 */
    uint8_t   pad64[4];
    RingNode *ring;       /* +0x68: the sentinel of the ring list (the nodes are freed by the land animal) */
    int       ringCount;  /* +0x6C */
    uint8_t   pad70[5];
    uint8_t   byte75;     /* +0x75: 10 */
    uint8_t   pad76[6];
    int       field7C;    /* +0x7C: 0 */
    int       field80;    /* +0x80: -1 */
    uint8_t   pad84[4];
    int       field88;    /* +0x88 */
    int       field8C;    /* +0x8C */
    int       field90;    /* +0x90 */
    int       field94;    /* +0x94 */
    int       field98;    /* +0x98 */
    int       field9C;    /* +0x9C */
    uint8_t   padA0[4];
    int       fieldA4;    /* +0xA4: -1 (set by the land animal constructor) */
    int       fieldA8;    /* +0xA8: 0 (set by the land animal constructor) */
};

static_assert(sizeof(CAnimal) == 0xAC, "animal size");
static_assert(offsetof(CAnimal, ring) == 0x68, "ring");
static_assert(offsetof(CAnimal, byte75) == 0x75, "byte75");
static_assert(offsetof(CAnimal, field80) == 0x80, "field80");
static_assert(offsetof(CAnimal, fieldA4) == 0xA4, "fieldA4");

/* 0x586050 (thiscall, one argument: the index): the count of entries of the kind's table, read from the object
   at +0x77C of obj (the global object at 0xA32A1C is passed by the caller) */
uint32_t KindTableCount(void *obj, int index);

}
}

/* the hook entries */
game::animals::CAnimal *CC_THISCALL S4R_CAnimal_Construct(game::animals::CAnimal *self, int x, int y, int kind, int id);
uint32_t CC_THISCALL S4R_KindTableCount(void *obj, int index);

#endif
