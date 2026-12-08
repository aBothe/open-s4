/* game/CDecoObject.hpp - a deco object of the shared object table (kind ObjectKind::DecoObject, the byte at +0x0A is 0x20).
   RTTI CDecoObject (vtable 0x5C25A4), derived from ObjectBase; its vtable slots 3 to 24 are the base's. Still original:
   the save (slot 1, 0x40DC20, the chunk's entry), the destructor (slot 2 and 0x40DB60), the load from a stream (0x40DB70)
   and the interface (0x5C24AC). The class name and the slot names are guesses from what the functions do. */
#ifndef S4R_CDECOOBJECT_HPP
#define S4R_CDECOOBJECT_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

namespace game {

/* whether a building can be placed over a deco object (the byte at +0x44; the deco chunk writes it as a bool) */
enum class BuildOverRule : uint8_t {
    TooBig = 0,         /* too big to build over (the cell word of the object is cleared when it is destroyed) */
    CanBuildOver = 1,   /* a building can be placed over it */
};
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

    /* 0x40DB40 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Destruct; with bit 0
       of the flags the object goes back to the deco pool (0x40DD40). Returns the object. */
    CDecoObject *ScalarDeleting(unsigned flags);
    /* 0x40DB60 (thiscall, no arguments): sets the vtable to CDecoObject's and runs DestructInterface */
    void Destruct();
    /* 0x40D800 (thiscall, no arguments): the interface's destructor body. The vtable is the interface's, then (when buildOver is TooBig) the cell word of this object's cell in the table at 0x6829A4 is cleared; the element array at +0x38
       to +0x40 is freed, and the object base's destructor runs last. */
    void DestructInterface();

    uint8_t  pad24[0x38 - 0x24];
    uint32_t elementsBegin;   /* +0x38: the element array (0x18 bytes each, vtable 0x5C2524), freed by DestructInterface */
    uint32_t elementsEnd;     /* +0x3C */
    uint32_t elementsLimit;   /* +0x40 */
    uint8_t  pad44[0x44 - 0x44];
    BuildOverRule buildOver; /* +0x44: see BuildOverRule */
    uint8_t  pad45[0x48 - 0x45];
    uint8_t  flag48;     /* +0x48: a bool the load (0x40DB70) reads */
    uint8_t  flag49;     /* +0x49: a bool the load (0x40DB70) reads */
    uint8_t  byte4A;     /* +0x4A: a byte the load (0x40DB70) reads */
    uint8_t  pad4B;
    uint16_t word4C;     /* +0x4C: a word the load (0x40DB70) reads */
};

static_assert(offsetof(CDecoObject, elementsBegin) == 0x38, "elementsBegin");
static_assert(offsetof(CDecoObject, elementsEnd) == 0x3C, "elementsEnd");
static_assert(offsetof(CDecoObject, elementsLimit) == 0x40, "elementsLimit");
static_assert(offsetof(CDecoObject, buildOver) == 0x44, "buildOver");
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
game::CDecoObject *CC_THISCALL S4R_CDecoObject_ScalarDeleting(game::CDecoObject *self, unsigned flags);
void CC_THISCALL S4R_CDecoObject_Destruct(game::CDecoObject *self);
void CC_THISCALL S4R_CDecoObject_DestructInterface(game::CDecoObject *self);

#endif
