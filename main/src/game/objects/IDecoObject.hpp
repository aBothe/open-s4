/* game/objects/IDecoObject.hpp - the interface of the decorative objects (RTTI IDecoObject, vtable 0x5C24AC, 29 slots):
   the base of CDecoObject, CHive, CMushroom, CPlant, CShadowHerb, CStone and CTree. It adds slot 28 and the byte +0x44. */
#ifndef S4R_IDECOOBJECT_HPP
#define S4R_IDECOOBJECT_HPP

#include "msvc6.h"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/BuildOverRule.hpp"
#include "msvc6_stream.h"

namespace game::simulation {

class IDecoObject : public IAnimatedEntity {
public:
    /* slot 28 (0x40DA00): a type word of the object; CShadowHerb, CStone and CTree override it */
    virtual int32_t EntitySlot28(int32_t value);
    /* slot 1 (0x40D9A0): SaveInterface */
    void WriteSaveRecord(msvc6::OStream &stream) override;
    /* slot 2 (0x40D750; the destructor body 0x40D800): when the object cannot be built over (buildOver TooBig) its cell of
       the object store is cleared; then the entity's destructor */
    ~IDecoObject() override;

    /* 0x40D640 (thiscall, five arguments: x, y, word0C, the id, the flag; ret 0x14): the base constructor of an object
       placed by the map. +0x34 and the buildOver byte (+0x44) get the flag; the type gets word0C's low word; the flags get
       Visible; the position is (y << 16) + x, or 0 when the flag is not 0; the cell word of (x, y) gets the id. */
    IDecoObject(int x, int y, int word0C, int id, uint8_t flag);
    /* 0x40D770 (thiscall, four arguments: the record, the id, x, y; ret 0x10): the constructor from another object's
       record (its type, the word at +0x0C). The id's low byte goes to +0x34; buildOver is TooBig. */
    IDecoObject(const uint8_t *record, int id, int x, int y);
    /* 0x40D910 (thiscall, one argument: the stream; ret 4): the load: the entity's part, then the version (must be 1; else
       the object is destructed and the invalid map exception thrown) and the bool at +0x44 */
    explicit IDecoObject(msvc6::IStream &stream);

    /* 0x40D9A0 (thiscall, one argument: the stream; ret 4): the record of 0x470B10, then the version 1 and buildOver */
    void SaveInterface(msvc6::OStream &stream);

    /* 0x40DA00 (thiscall, one argument: a bool; ret 4): the word at +0x0C looked up in the table (the first lookup for a
       nonzero argument, else the second); the word itself when the lookup finds nothing */
    int LookupWord0C(bool first);
    /* 0x40D540 (cdecl): the table at 0x6268F0 (8-byte entries: key, value); a zero key ends it. The value of the first
       entry whose key is the argument; 0 when there is none. */
    static int CC_CDECL LookupTableKeyFirst(int key);
    /* 0x40D580 (cdecl): the same table; the key of the first entry whose value is the argument; 0 when there is none */
    static int CC_CDECL LookupTableKeySecond(int value);
    /* the table of the two lookups: entries of 8 bytes, the key at +0, the value at +4, and the key of the next entry at
       +8 (its names are guesses from the two lookups) */
    static uint32_t &TableKeyAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F0u + 8 * index); }
    static uint32_t &TableValueAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F4u + 8 * index); }
    static uint32_t &TableNextKeyAt(uint32_t index) { return GAME_VAR(uint32_t, 0x006268F8u + 8 * index); }

    /* the image of graphicsJob goes to the draw record with its kind, no selection mark and the visibility */
    DrawRecord *DrawImage(uint8_t drawKind, uint32_t frame, int direction);

    BuildOverRule buildOver; /* +0x44: see BuildOverRule */
    uint8_t pad45[0x48 - 0x45];
};

static_assert(sizeof(IDecoObject) == 0x48, "IDecoObject size");
static_assert(offsetof(IDecoObject, buildOver) == 0x44, "buildOver");

}

#endif
