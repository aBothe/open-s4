/* game/ai/CAINormalSectorAI.hpp - CAINormalSectorAI (vtable 0x5F7324): the normal AI of one sector. Its Load and Save call the
   CAISectorAI Load and Save (0x5101D0 and 0x510270) on the same object, which lays out the object up to +0x108, and then load
   or save twenty-five embedded sub-objects at offsets from +0x108 to +0xD28. Rebuilt: Load (slot 5, 0x512E80) and Save (slot 6,
   0x513070), both stdcall with the object and the stream (ret 8). The other slots stay original: 0 (0x510410),
   2 (0x5104C0), 3 (0x5104E0), 4 (the deleting destructor 0x512CD0) and 7 (0x5134A0).
   Slot 1 (0x513BF0) is rebuilt as a stdcall member with the object as its one argument (ret 4). Slot 8 (0x513DE0, a debug dump) is rebuilt as a thiscall member with no arguments. Slot 9 (0x512CC0, returns true) is rebuilt
   as a thiscall member with no arguments. Slot 10 (0x5136E0) is rebuilt as a thiscall member with one record argument. The sub-objects' own code stays original. The inheritance is inferred from the base calls and from the object
   layout continuing after the base's block at +0xE8; it is not settled. Namespace game::ai. */
#ifndef S4R_CAINORMALSECTORAI_HPP
#define S4R_CAINORMALSECTORAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAINormalSectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x512E80 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x513070 (slot 6), ret 8 */
    bool Slot9();                                                                          /* 0x512CC0 (slot 9), ret 0: returns true */
    void Slot8();                                                                          /* 0x513DE0 (slot 8), ret 0: a debug dump */
    void Slot1();                                                                          /* 0x513BF0 (slot 1), stdcall, ret 4: a child step */
    bool Slot10(const uint32_t *record);                                                   /* 0x5136E0 (slot 10), ret 4: a record dispatch */

    /* the offsets of the embedded sub-objects (each one's first dword is its vtable pointer): group 1 (Load through vtable
       slot 0, Save through slot 1) and group 2 (Load through slot 3, Save through slot 4) */
    enum : uint32_t {
        kPart108 = 0x108, kPart294 = 0x294, kPart420 = 0x420, kPart5AC = 0x5AC,
        kPart738 = 0x738, kPart8C4 = 0x8C4, kPart914 = 0x914, kPart964 = 0x964,
        kPart9B4 = 0x9B4, kPartA04 = 0xA04, kPartA54 = 0xA54, kPartAA4 = 0xAA4,
        kPartAF4 = 0xAF4, kPartB44 = 0xB44, kPartB70 = 0xB70, kPartB98 = 0xB98,
        kPartBC0 = 0xBC0, kPartBE8 = 0xBE8, kPartC14 = 0xC14, kPartC3C = 0xC3C,
        kPartC84 = 0xC84, kPartCB0 = 0xCB0, kPartCD8 = 0xCD8, kPartD00 = 0xD00,
        kPartD28 = 0xD28
    };

    /* the fields used by the rebuilt Slot10 (offsets; the rest of the layout is not settled) */
    enum : uint32_t {
        kSectorRef = 0x004,     /* a pointer to an object whose +0x0C is compared (record type 3) */
        kPart5C = 0x05C,        /* an embedded object, called as this (0x514CD0, record type 28) */
        kCount9C0 = 0x9C0,      /* a dword: the count that gates record type 28 */
        kListHead9C4 = 0x9C4,   /* a pointer to a linked list of records, each with its code at +0 and next at +0x10 */
        kCB4 = 0xCB4,           /* a dword compared in the tail of record type 28 */
        kCB8 = 0xCB8,           /* a dword added to the global counter in the tail of record type 28 */
        kCB0Ptr = 0xCC4,       /* a pointer at +0x14 of the embedded object kPartCB0 */
        kBaseX = 0x0F8,         /* a dword: the base x of the sector (slot 8) */
        kBaseY = 0x0FC,         /* a dword: the base y of the sector (slot 8) */
        kSectorNumber = 0x104,  /* a dword: the sector number (slot 8) */
        kReservoirs = 0x020,    /* kReservoirCount pointers to reservoirs (4 bytes each), each with its count at +0x0C */
        kReservoirCount = 15,
        kChildCount = 0xD98,    /* a dword: the count of the child pointers at kChildren */
        kChildren = 0xD9C       /* an array of child pointers (4 bytes each) */
    };

    /* a child record of the kChildren array: only the fields Slot1 touches (the rest of the layout is not settled) */
    struct ChildRecord {
        uint32_t vptr;          /* +0x00: the child's vtable; its slot 1 is called with the child as its one argument */
        uint32_t pad04[4];
        uint32_t listCount;     /* +0x14: zeroed on the flagged path of Slot1 */
        uint32_t pad18;
        uint32_t listTail;      /* +0x1C: the value the list head is set to on the flagged path */
        uint32_t listHead;      /* +0x20 */
    };

    uint32_t vptr;          /* +0x00: the vtable 0x5F7324 */
};
}

static_assert(offsetof(game::ai::sectors::CAINormalSectorAI, vptr) == 0x00, "CAINormalSectorAI layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, listCount) == 0x14, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, listTail) == 0x1C, "ChildRecord layout");
static_assert(offsetof(game::ai::sectors::CAINormalSectorAI::ChildRecord, listHead) == 0x20, "ChildRecord layout");

/* hook entry points (the rebuilt code of CAINormalSectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAINormalSectorAI_Load(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x512E80 (slot 5) */
void CC_STDCALL S4R_CAINormalSectorAI_Save(game::ai::sectors::CAINormalSectorAI *self, io::stream::CMemStream *stream); /* 0x513070 (slot 6) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot8(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x513DE0 (slot 8, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x512CC0 (slot 9, ret 0) */
void CC_STDCALL S4R_CAINormalSectorAI_Slot1(game::ai::sectors::CAINormalSectorAI *self);                                  /* 0x513BF0 (slot 1, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot10(game::ai::sectors::CAINormalSectorAI *self, const uint32_t *record);         /* 0x5136E0 (slot 10, ret 4) */

#endif
