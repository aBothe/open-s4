/* game/objects/IDecoObject.hpp - the interface of the decorative objects (RTTI IDecoObject, vtable 0x5C24AC, 29 slots):
   the base of CDecoObject, CHive, CMushroom, CPlant, CShadowHerb, CStone and CTree. It adds slot 28 and the byte +0x44. */
#pragma once

#include "msvc6.h"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/BuildOverRule.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"

namespace game::simulation {

class IDecoObject : public IAnimatedEntity {
public:
    /* the kinds of the object table that are of this class (CObjectList::Get) */
    static constexpr bool AcceptsKind(ObjectKind kind) { return kind == ObjectKind::DecoObject; }

    /* slot 28 (0x40DA00): a type word of the object; CShadowHerb, CStone and CTree override it */
    virtual int32_t EntitySlot28(int32_t value);
    /* slot 1 (0x40D9A0): SaveInterface */
    void WriteSaveRecord(io::stream::TextWriter &stream) override;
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
    explicit IDecoObject(io::stream::TextReader &stream);

    /* 0x40D9A0 (thiscall, one argument: the stream; ret 4): the record of 0x470B10, then the version 1 and buildOver */
    void SaveInterface(io::stream::TextWriter &stream);

    /* 0x40DA00 (thiscall, one argument: a bool; ret 4): the word at +0x0C looked up in the table (the first lookup for a
       nonzero argument, else the second); the word itself when the lookup finds nothing */
    int LookupWord0C(bool first);
    /* 0x40D540 (cdecl): the table kKeyTable (key, value); a zero key ends it. The value of the first
       entry whose key is the argument; 0 when there is none. */
    static int CC_CDECL LookupTableKeyFirst(int key);
    /* 0x40D580 (cdecl): the same table; the key of the first entry whose value is the argument; 0 when there is none */
    static int CC_CDECL LookupTableKeySecond(int value);
    /* the table of the two lookups (0x6268F0 of the original) */
    struct KeyEntry {
        uint32_t key;
        uint32_t value;
    };
    static constexpr KeyEntry kKeyTable[60] = {
        {1, 27}, {2, 28}, {3, 23}, {4, 24}, {5, 25}, {6, 26},
        {7, 27}, {8, 28}, {9, 29}, {10, 29}, {11, 31}, {12, 31},
        {13, 23}, {14, 24}, {43, 114}, {44, 112}, {45, 111}, {46, 113},
        {47, 113}, {48, 112}, {49, 111}, {160, 114}, {56, 233}, {57, 234},
        {58, 235}, {59, 236}, {60, 237}, {61, 238}, {62, 239}, {63, 240},
        {64, 241}, {65, 242}, {66, 243}, {67, 244}, {68, 245}, {69, 246},
        {70, 247}, {71, 248}, {72, 249}, {73, 250}, {74, 251}, {75, 252},
        {41, 253}, {124, 137}, {125, 138}, {126, 139}, {127, 140}, {128, 141},
        {129, 142}, {130, 143}, {131, 144}, {132, 145}, {133, 146}, {134, 147},
        {135, 148}, {136, 149}, {89, 150}, {215, 151}, {51, 51}, {0, 0},
    };
    static uint32_t TableKeyAt(uint32_t index) { return kKeyTable[index].key; }
    static uint32_t TableValueAt(uint32_t index) { return kKeyTable[index].value; }
    static uint32_t TableNextKeyAt(uint32_t index) { return kKeyTable[index + 1].key; }

    /* the image of graphicsJob goes to the draw record with its kind, no selection mark and the visibility */
    DrawRecord *DrawImage(uint8_t drawKind, uint32_t frame, int direction);

    BuildOverRule buildOver; /* +0x44: see BuildOverRule */
    uint8_t pad45[0x48 - 0x45];
};

static_assert(sizeof(IDecoObject) == 0x48, "IDecoObject size");
static_assert(offsetof(IDecoObject, buildOver) == 0x44, "buildOver");

}
