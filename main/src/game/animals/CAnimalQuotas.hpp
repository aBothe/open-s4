/* game/animals/CAnimalQuotas.hpp - the spawn quota object of the animal manager (no RTTI: a guess from the code),
   see s4.h. It lives at CAnimalManager+0x184 and is 0x38 bytes. +0x00 is the pointer to the random block (8 bytes:
   a seed, 0x12CC2A5 at creation, and the draw count). Four quota triples follow, each (limit, count, overflow):
   +0x08/+0x0C/+0x10, +0x14/+0x18/+0x1C, +0x20/+0x24/+0x28, +0x2C/+0x30/+0x34. The constructor (0x413F40) does not
   set the last four bytes of the object. */
#ifndef S4R_CANIMALQUOTAS_HPP
#define S4R_CANIMALQUOTAS_HPP

#include "msvc6.h"
#include "util/CRandom.hpp"

namespace game {
namespace animals {

class CAnimalQuotas {
public:
    /* 0x413F40 (fastcall): the constructor; a new random block, the first 0x28 bytes after it zeroed */
    CAnimalQuotas *Construct();
    /* 0x413F90 (fastcall): frees the random block and clears the pointer */
    void ReleaseRandom();
    /* 0x4141E0 / 0x414260 / 0x4142C0 (thiscall): the limit of quota slot 1, 2 or 3 (the first triple, the second
       at +0x14, the third at +0x20). The fourth one (+0x2C) is set by 0x414330, not rebuilt yet. */
    void SetLimit(int slot, int value);
    /* 0x4141F0 (thiscall, two arguments): the random block draws the frame 0xB + (draw % 3); when an effect of
       that frame is added at (x, y), quota 1 counts it */
    int CountRandomKind(int x, int y);
    /* 0x414270 / 0x4142D0 / 0x414330 (thiscall, two arguments): the same with frame 0xE / 0xF / 0x11, counted in
       quota 2 / 3 / 4 */
    int CountKind14(int x, int y);
    int CountKind15(int x, int y);
    int CountKind17(int x, int y);

    /* 0x413FB0 (thiscall, four arguments; ret 0x10; no result that a caller reads): an animal effect has ended its move.
       The effects (slot 13) give its kind (0xB .. 0x12), cell and direction; the move of the kind (0xB..0xD: MoveButterfly,
       0xE: MoveBird, 0xF and 0x10: MoveSeagull, 0x11 and 0x12: StayMove) starts the next one. When that says so and the
       camera is near, the kind's sound may be played. The two middle arguments are not read; stepAndDirection holds the
       direction in byte 0 and a count in byte 1. The name is a guess. */
    void ContinueAnimalMove(int32_t effect, int32_t unused1, int32_t unused2, uint32_t stepAndDirection);
    /* 0x414370 (thiscall, five arguments; ret 0x14): the next move of a butterfly (kinds 0xB..0xD, quota 1); false when
       the animal was removed or the move message was refused. The kind names of the three moves are guesses from the
       spawns that count in the same quota. */
    bool MoveButterfly(int32_t effect, int32_t x, int32_t y, uint32_t direction, uint32_t stepAndDirection);
    /* 0x4145F0 (thiscall, four arguments; ret 0x10): the same for a bird (kind 0xE, quota 2) */
    bool MoveBird(int32_t effect, int32_t x, int32_t y, uint32_t stepAndDirection);
    /* 0x414880 (thiscall, four arguments; ret 0x10): the same for a seagull (kinds 0xF and 0x10, quota 3) */
    bool MoveSeagull(int32_t effect, int32_t x, int32_t y, uint32_t stepAndDirection);
    /* 0x414BB0 (thiscall, four arguments; ret 0x10): the move of the kinds 0x11 and 0x12: nothing, returns true */
    bool StayMove(int32_t effect, int32_t x, int32_t y, uint32_t direction);

    util::CRandom *random;   /* +0x00: the quotas' own generator */
    int      pad04;          /* +0x04: not used */
    int      limit1;         /* +0x08 */
    int      count1;         /* +0x0C */
    int      overflow1;      /* +0x10 */
    int      limit2;         /* +0x14 */
    int      count2;         /* +0x18 */
    int      overflow2;      /* +0x1C */
    int      limit3;         /* +0x20 */
    int      count3;         /* +0x24 */
    int      overflow3;      /* +0x28 */
    int      limit4;         /* +0x2C: the fourth quota, not set by the initialiser */
    int      count4;         /* +0x30 */
    int      overflow4;      /* +0x34 */
};

static_assert(sizeof(CAnimalQuotas) == 0x38, "quota object size");
static_assert(offsetof(CAnimalQuotas, random) == 0x00, "random");
static_assert(offsetof(CAnimalQuotas, limit1) == 0x08, "limit1");
static_assert(offsetof(CAnimalQuotas, limit2) == 0x14, "limit2");
static_assert(offsetof(CAnimalQuotas, limit3) == 0x20, "limit3");
static_assert(offsetof(CAnimalQuotas, limit4) == 0x2C, "limit4");

}
}

/* the hook entries (thiscall with one argument, fastcall without) */
game::animals::CAnimalQuotas *CC_FASTCALL S4R_CAnimalQuotas_Construct(game::animals::CAnimalQuotas *self);
void CC_FASTCALL S4R_CAnimalQuotas_ReleaseRandom(game::animals::CAnimalQuotas *self);
void CC_THISCALL S4R_CAnimalQuotas_SetLimit1(game::animals::CAnimalQuotas *self, int value);
void CC_THISCALL S4R_CAnimalQuotas_SetLimit2(game::animals::CAnimalQuotas *self, int value);
void CC_THISCALL S4R_CAnimalQuotas_SetLimit3(game::animals::CAnimalQuotas *self, int value);
int CC_THISCALL S4R_CAnimalQuotas_CountRandomKind(game::animals::CAnimalQuotas *self, int x, int y);
int CC_THISCALL S4R_CAnimalQuotas_CountKind14(game::animals::CAnimalQuotas *self, int x, int y);
int CC_THISCALL S4R_CAnimalQuotas_CountKind15(game::animals::CAnimalQuotas *self, int x, int y);
int CC_THISCALL S4R_CAnimalQuotas_CountKind17(game::animals::CAnimalQuotas *self, int x, int y);
void CC_THISCALL S4R_CAnimalQuotas_ContinueAnimalMove(game::animals::CAnimalQuotas *self, int32_t effect, int32_t unused1,
                                                     int32_t unused2, uint32_t stepAndDirection); /* 0x413FB0 (ret 0x10) */
bool CC_THISCALL S4R_CAnimalQuotas_StayMove(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                           uint32_t direction); /* 0x414BB0 (ret 0x10) */
bool CC_THISCALL S4R_CAnimalQuotas_MoveButterfly(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                                uint32_t direction, uint32_t stepAndDirection); /* 0x414370 (ret 0x14) */
bool CC_THISCALL S4R_CAnimalQuotas_MoveBird(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                           uint32_t stepAndDirection); /* 0x4145F0 (ret 0x10) */
bool CC_THISCALL S4R_CAnimalQuotas_MoveSeagull(game::animals::CAnimalQuotas *self, int32_t effect, int32_t x, int32_t y,
                                              uint32_t stepAndDirection); /* 0x414880 (ret 0x10) */

#endif
