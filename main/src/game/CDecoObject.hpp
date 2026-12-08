/* game/CDecoObject.hpp - a deco object of the shared object table (kind ObjectKind::DecoObject, the byte at +0x0A is 0x20).
   RTTI CDecoObject (vtable 0x5C25A4), derived from ObjectBase; its vtable slots 3 to 24 are the base's. Still original:
   the save (slot 1, 0x40DC20, the chunk's entry), the destructor (slot 2 and 0x40DB60), the load from a stream (0x40DB70)
   and the interface (0x5C24AC). The class name and the slot names are guesses from what the functions do. */
#ifndef S4R_CDECOOBJECT_HPP
#define S4R_CDECOOBJECT_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

namespace game {

class CDecoObject : public ObjectBase {
public:
    /* 0x40DB30 (thiscall, no arguments; ret 0): virtual slot 0. The dword at 0x626AD0 */
    int ClassWord();
    /* 0x40DB00 (thiscall, one argument; ret 4): virtual slot 6. Always 1 */
    int ReturnOneArg(int unused);
    /* 0x40DB10 (thiscall, one argument; ret 4): virtual slot 8. Nothing */
    void NoOpArg(int unused);
    /* 0x40DB20 (thiscall, no arguments; ret 0): virtual slot 10. Always 1 */
    int ReturnOne();
    /* 0x40DAF0 (thiscall, no arguments; ret 0): virtual slot 25. Nothing */
    void NoOpSlot25();

    uint8_t  pad24[0x44 - 0x24];
    uint8_t  flag44;     /* +0x44: the flag the deco chunk writes as a bool (SaveDecoCallback) */
    uint8_t  pad45[0x48 - 0x45];
    uint8_t  flag48;     /* +0x48: a bool the load (0x40DB70) reads */
    uint8_t  flag49;     /* +0x49: a bool the load (0x40DB70) reads */
    uint8_t  byte4A;     /* +0x4A: a byte the load (0x40DB70) reads */
    uint8_t  pad4B;
    uint16_t word4C;     /* +0x4C: a word the load (0x40DB70) reads */
};

static_assert(offsetof(CDecoObject, flag44) == 0x44, "flag44");
static_assert(offsetof(CDecoObject, flag48) == 0x48, "flag48");
static_assert(offsetof(CDecoObject, byte4A) == 0x4A, "byte4A");
static_assert(offsetof(CDecoObject, word4C) == 0x4C, "word4C");

}

/* the hook entries (thiscall) */
uint32_t CC_THISCALL S4R_CDecoObject_ClassWord(game::CDecoObject *self);
int CC_THISCALL S4R_CDecoObject_ReturnOneArg(game::CDecoObject *self, int unused);
void CC_THISCALL S4R_CDecoObject_NoOpArg(game::CDecoObject *self, int unused);
int CC_THISCALL S4R_CDecoObject_ReturnOne(game::CDecoObject *self);
void CC_THISCALL S4R_CDecoObject_NoOpSlot25(game::CDecoObject *self);

#endif
