/* game/simulation/CDecoObjects.hpp - the deco object manager at 0x682A38 (CDecoObjects is our name: no RTTI class; a guess from its contents).
   Its first member is the deco objects' block pool (trees, stones, plants, mushrooms, hives and shadow herbs are blocks of it),
   a flag byte at +0x1C that the savegame writes first, and the cell functions the gardener, the mushroom farmer and the
   landscape tick call. The object is not constructed by the rebuild (fixed address), so sizeof is only a lower bound. */
#ifndef S4R_CDECOOBJECTS_HPP
#define S4R_CDECOOBJECTS_HPP

#include "s4.h"
#include "msvc6.h"
#include "util/BlockPool.hpp"
#include "game/simulation/DecoRing.hpp"

namespace io {
class CMapFile;
}

namespace game::simulation {

class CDecoObjects {
public:
    static CDecoObjects &Instance() { alignas(4) static uint8_t storage[0x9F44]; return *reinterpret_cast<CDecoObjects *>(storage); } /* the object at 0x682A38 */

    /* +0x00: the deco objects' block pool */
    util::BlockPool pool;
    int32_t objectXmlVersion;        /* +0x18: the ObjectXMLVersion value read by LoadObjectInfo (zeroed by Construct) */
    uint8_t isObjectInfoLoaded;                  /* +0x1C: a bool the savegame writes first (SaveDecoObjects); not read by the rebuilt code */

    /* 0x40DCD0 (cdecl, one argument: the size; ret 0): a block of the pool (util::BlockPool::AllocBlock) */
    static void *AllocBlock(int size) { return Instance().pool.AllocBlock(size); }
    /* 0x40DD40 (cdecl, one argument: the block; ret 0): the block goes back to the pool (util::BlockPool::FreeBlock) */
    static void FreeBlock(void *block) { Instance().pool.FreeBlock(block); }
    /* 0x40EA50 (stdcall, one argument, ret 4): deletes the object of the id when it is a deco object (kind ObjectKind::DecoObject,
       0x20). Id 0, an empty slot and the other kinds are left alone. The deletion is CObjectList::Delete on the manager at 0xA32A2C. */
    static void DeleteCellObject(int id);

    /* 0x40E100 (thiscall, no arguments; ret 0): zeroes the 0x2583 dwords from +0x20 (the cell arrays of this manager; rep stosd).
       CLogic::DtorBody calls it as the destructor body of the object at 0x682A38. */
    void ClearCells();
    /* 0x40DF80 (thiscall, no arguments; ret 0; returns this): the constructor of the object at 0x682A38: the block pool (the largest
       of seven sizes, 0x20 per chunk, no debug), the counter at +0x18 and the flag at +0x1C are zeroed, the 0x246 dwords from +0x962C
       are zeroed, then ClearCells. See CDecoObjects_Construct.cpp. */
    CDecoObjects *Construct();
    /* 0x40E370 (thiscall, one stack argument: the map file; ret 4): clears the cells and loads chunk 0xA4 of a save
       (CDecoObjects_Load.cpp). */
    void Load(io::CMapFile &file);

    /* 0x40EAC0 (thiscall, no arguments; ret 0): when isObjectInfoLoaded is clear, the object table is loaded from GameData\ObjectInfo.xml
       (0x4100E0, thiscall on this: LoadObjectInfo once it is hooked); then isObjectInfoLoaded becomes 1. Called by CMapGeneratorHost::Construct and by an
       original caller at 0x4E47DF. */
    void EnsureObjectInfoLoaded();

    /* 0x4100E0 (thiscall, no arguments; ret 0): the object table from GameData\ObjectInfo.xml, parsed by AdvXMLParser through
       io/xml/AdvXmlBridge.h (CDecoObjects_LoadObjectInfo.cpp). EnsureObjectInfoLoaded calls it by address. */
    void LoadObjectInfo();

    /* 0x40EA10 (thiscall, one argument: the id; ret 4): removes the deco object of the id. For an id other than 0 the object's
       position (x: the low word, y: the high word, signed) and its type go to 0x40ECA0 (thiscall on this, with 0 as the last
       argument; that routine reads ecx through 0x40EAE0, so this is passed on), then CObjectList::Delete removes the object. There
       is no check of the table entry, as in the original. The callers pass the manager as this. */
    void RemoveObject(int id);

    /* The cell functions (names are guesses from the callers): */
    /* 0x40FCC0 (thiscall, two arguments: the cell index and a second value, 0 in the landscape tick; ret 8): the tick's work on a
       cell (CDecoObjects_UpdateCell.cpp). No caller reads its eax. The EH frame is not reproduced. */
    void UpdateCell(int cell, int arg);

    /* 0x40EFD0 (thiscall, seven stack arguments; ret 0x1C): creates (id 0) or loads (id and stream set) a deco object and returns
       its id. The body is in CDecoObjects_CreateObject.cpp (the groups of the listing's dispatch). */
    int CreateObject(int x, int y, int kind, int variant, int pooled, int id, void *stream);

    /* the kinds 124..136 (group C of CreateObject): the id of each kind at +0x1358 (a dword per kind), the count of those
       objects at +0x1546 and the byte at +0x1544 that is set to 12 while the count is zero */
    uint32_t &GroupCId(int kind) { return cellArea.groupC.ids[kind]; }
    uint8_t &GroupCCount() { return cellArea.groupCBytes.count; }
    uint8_t &GroupCLimit() { return cellArea.groupCBytes.limit; }

    /* the ring of the kind, at +0x20 + 0x84 * kind */
    DecoRing &Ring(int kind) { return cellArea.rings[kind]; }

    /* 0x40FC10 (thiscall, four arguments: x, y, the object's type and its slot-10 answer; ret 0x10): the cell marks of a deco
       object at (x, y). It deletes the object of the cell's word (DeleteCellObject), then RemoveAt (x, y, objectType, slot10Answer, 1).
       Returns the eax of RemoveAt; the original's callers that return straight away pass it on, so it is not made void. */
    int32_t SetCellMarks(int x, int y, int objectType, int slot10Answer);

    /* 0x40E9A0 (thiscall, five arguments: x, y, the old value and two zeros; ret 0x14): the mushroom farmer's removal at (x, y).
       Calls 0x40EFD0 with (x, y, old, arg4, arg5, 0, 0) and returns its eax. */
    int RemoveAt(int x, int y, uint32_t old, int variant, int pooled);

    /* 0x40E8D0 (thiscall, five arguments x, y, value, a4, a5; ret 0x14; not virtual): 0x40EFD0 (x, y, value, a4, a5, 0, 0; ret 0x1C)
       and then 0x40EB20 (x, y, value, 0; ret 0x10) run; returns the eax of 0x40EFD0 (CDecoObjects.cpp) */
    uint32_t MarkCell(int x, int y, int value, int variant, int pooled);

    /* the 8-byte records of the table at +0x962C (indexed by the kind, the table follows the cell arrays of ClearCells) */
    struct KindRecord {
        uint8_t flag;       /* +0: the flag byte */
        uint8_t unknown1[2];
        uint8_t endA;       /* +3 */
        uint8_t endB;       /* +4 */
        uint8_t unknown5[2];
        uint8_t objectFlag; /* +7: the last constructor argument of the kinds outside the rings (0x4100E0 writes it) */
    };

    static constexpr unsigned kKindCount = 0x123;

    /* +0x20 .. +0x962B: the cell arrays that ClearCells zeroes: a ring per kind, over which the group C values lie */
    union CellArea {
        uint32_t dwords[0x2583];
        DecoRing rings[kKindCount];
        struct {
            uint8_t unnamed[0x1358 - 0x20];
            uint32_t ids[(0x157C - 0x1358) / 4]; /* +0x1358: by kind */
        } groupC;
        struct {
            uint8_t unnamed[0x1544 - 0x20];
            uint8_t limit;    /* +0x1544 */
            uint8_t unnamed1545;
            uint8_t count;    /* +0x1546 */
        } groupCBytes;
    } cellArea;
    KindRecord kindRecords[kKindCount]; /* +0x962C */

    KindRecord &Record(int kind) { return kindRecords[kind]; }

    /* 0x40EAE0 (thiscall, four stack arguments: kind, the byte flag, the dword endA, the dword endB; ret 0x10): reads the record
       of kind: the flag byte, and endA and endB as dwords (each zero-extended) through the three pointers. */
    void ReadKindRecord(uint32_t kind, uint8_t *flag, uint32_t *endA, uint32_t *endB);

    /* 0x40EE20 (stdcall, three stack arguments: kind, a, b; ret 0xC; ecx is not read, so this is a static member): a code of the
       deco pile from the table of eight kinds (the jump table at 0x40EFA8): kind 0 gives 0xA2, 1 gives 0xD3, 5 gives 0xD8, 6
       gives 0xD9 and 7 gives 0xFF; kinds 2, 3 and 4 draw from the game's random generator (see the .cpp); any other kind gives 0.
       The callers are the farm and the simple building roles: kind is the pile entry's byte +6, a the race, b the cell's byte +1. */
    __attribute__((noinline)) static uint32_t CC_STDCALL ChooseCode(uint32_t kind, uint32_t a, uint32_t b);

    /* 0x40EB20 (thiscall, four stack arguments: x, y, kind, pileFlag; ret 0x10; the eax at the ret is not read by any caller): reads the
       kind record (ReadKindRecord) and sets the cell marks of the object kind around (x, y): bit 0x40 on the ring cells, bit 2 on
       (x, y) when the record's flag is set; pileFlag (low byte) also calls the tiling object's slot 3 and 4 for the ring cells. */
    __attribute__((noinline)) void MarkKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag);

    /* 0x4E5570 (cdecl, no arguments; ret 0): after a savegame's chunks are read: the kind cells of every map object of the types
       0x6B and 0x6D whose cell flag bit 2 is clear are marked (MarkKindCells with pileFlag = 1) */
    static void MarkLoadedKindCells();

    /* 0x40ECA0 (thiscall, four stack arguments: x, y, kind, pileFlag; ret 0x10; no caller reads its eax): the inverse of MarkKindCells:
       clears bit 0x40 (and bit 2 at (x, y) when the record's flag is set) and calls the tiling object's slots 5 and 6 for pileFlag. */
    void ClearKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag);

    /* 0x40E730 (thiscall, five stack arguments: x, y, kind, pileFlag, endBOffset; ret 0x14): true when the cell (x, y) and the cells of the kind's
       ring (the offsets between the record's words) are inside the map and free of the blocking flags (flag bits 0x7B); pileFlag == 0 also
       wants the word table (0x6829A4) at (x, y) to be zero. The eax of the original is a bool (al). */
    bool TestKindCells(int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag, uint32_t endBOffset);

    /* 0x4105E0 (thiscall on this, three stack arguments: x, y, flag; ret 0xC; returns eax): the id of the cell (x, y) is read from the
       id table 0x6829A4 (index y * width + x). A zero id returns 0. An id whose object is missing or not a deco object (kind 0x20)
       returns -1. A deco object with buildOver (+0x44) set has its cell id cleared and ClearKindCells (x, y, its type, 0) runs; any
       other deco object runs RemoveObject (the id) when the flag's low byte is zero, and its cell id stays as it is. Then the byte
       of the table 0x681E0C at the cell is cleared, and the result is 1. Called from the landscape code (0x40FD5F and others) and
       CDarkTribe::SetDarkLandFromDeco; the callers return eax on. */
    int32_t RemoveCellObject(int32_t x, int32_t y, uint32_t flag);

    /* 0x410690 (thiscall, three stack arguments: x, y, flag; ret 0xC; returns eax): RemoveCellObject with a4 = 1 for the
       ClearKindCells call (0x4105E0 passes 0). The rest is the same code, see CDecoObjects.cpp. */
    int32_t RemoveCellObjectWithA4(int32_t x, int32_t y, uint32_t flag, uint32_t pileFlag);

    /* 0x40E920 (thiscall, five stack arguments: x, y, kind, a4, a5; ret 0x14; returns eax): CreateObject (0x40EFD0) with
       (x, y, kind, a4, a5, 0, 0). When the object of the cell's id (ObjectStore at y * Size() + x) is a deco object whose word
       +0xC is the kind, MarkKindCells (x, y, kind, 1) runs. The result is the eax of CreateObject. */
    int CreateObjectMarkingKind(int x, int y, int kind, int variant, int pooled);

    /* 0x40E9D0 (thiscall, seven stack arguments: x, y, kind, variant, id, the pooled byte, stream; ret 0x1C; returns eax): CreateObject
       (0x40EFD0) with (x, y, kind, variant, pooled, id, stream), where pooled is the low byte of the sixth argument read as a flag
       (test al, al: 0 or 1). The argument names are guesses from CreateObject's parameters. */
    int CreateObjectByteFlag(int x, int y, int kind, int variant, int id, uint8_t pooledByte, void *stream);
};

static_assert(offsetof(CDecoObjects, pool) == 0x00, "pool");
static_assert(offsetof(CDecoObjects, objectXmlVersion) == 0x18, "objectXmlVersion");
static_assert(offsetof(CDecoObjects, isObjectInfoLoaded) == 0x1C, "isObjectInfoLoaded");
static_assert(sizeof(CDecoObjects::KindRecord) == 8, "KindRecord is 8 bytes (the table at +0x962C)");
static_assert(sizeof(CDecoObjects::CellArea) == 0x962C - 0x20, "the cell arrays");
static_assert(offsetof(CDecoObjects, cellArea) == 0x20, "cellArea");
static_assert(offsetof(CDecoObjects, kindRecords) == 0x962C, "kindRecords");
static_assert(sizeof(CDecoObjects) == 0x9F44, "CDecoObjects");

}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CDecoObjects_UpdateCell(game::simulation::CDecoObjects *self, int cell, int arg); /* 0x40FCC0 (ret 8) */

/* the hook entries (cdecl) */
void CC_CDECL S4R_CDecoObjects_FreeBlock(void *block);
void *CC_CDECL S4R_CDecoObjects_AllocBlock(int size);
/* 0x4116E0 (cdecl, one argument: the size; ret 0): the same code as 0x40DCD0 (a second copy of AllocBlock in the original, the same pool) */
void *CC_CDECL S4R_CDecoObjects_AllocBlock_4116E0(int size);
void CC_THISCALL S4R_CDecoObjects_Load(game::simulation::CDecoObjects *self, io::CMapFile *file); /* 0x40E370 (ret 4) */
void CC_THISCALL S4R_CDecoObjects_LoadObjectInfo(game::simulation::CDecoObjects *self); /* 0x4100E0 (ret 0) */
void CC_THISCALL S4R_CDecoObjects_ClearCells(game::simulation::CDecoObjects *self); /* 0x40E100 */
game::simulation::CDecoObjects *CC_THISCALL S4R_CDecoObjects_Construct(game::simulation::CDecoObjects *self); /* 0x40DF80 (ret 0; returns self) */
void CC_THISCALL S4R_CDecoObjects_EnsureObjectInfoLoaded(game::simulation::CDecoObjects *self); /* 0x40EAC0 (ret 0) */
void CC_THISCALL S4R_CDecoObjects_RemoveObject(game::simulation::CDecoObjects *self, int id); /* 0x40EA10 (thiscall, ret 4) */
void CC_STDCALL S4R_CDecoObjects_DeleteCellObject(int id); /* 0x40EA50 (ret 4) */
uint32_t CC_THISCALL S4R_CDecoObjects_MarkCell(game::simulation::CDecoObjects *self, int x, int y, int value, int variant, int pooled); /* 0x40E8D0 (ret 0x14) */
int32_t CC_THISCALL S4R_CDecoObjects_SetCellMarks(game::simulation::CDecoObjects *self, int x, int y, int objectType, int slot10Answer); /* 0x40FC10 (ret 0x10) */
int32_t CC_THISCALL S4R_CDecoObjects_RemoveAt(game::simulation::CDecoObjects *self, int x, int y, uint32_t old, int variant, int pooled); /* 0x40E9A0 (ret 0x14) */
void CC_THISCALL S4R_CDecoObjects_ReadKindRecord(game::simulation::CDecoObjects *self, uint32_t kind, uint8_t *flag, uint32_t *endA, uint32_t *endB); /* 0x40EAE0 (ret 0x10) */
uint32_t CC_STDCALL S4R_CDecoObjects_ChooseCode(uint32_t kind, uint32_t a, uint32_t b); /* 0x40EE20 (stdcall, ret 0xC) */
void CC_CDECL S4R_CDecoObjects_MarkLoadedKindCells(); /* 0x4E5570 */
void CC_THISCALL S4R_CDecoObjects_MarkKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag); /* 0x40EB20 (ret 0x10) */
void CC_THISCALL S4R_CDecoObjects_ClearKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag); /* 0x40ECA0 (ret 0x10) */
bool CC_THISCALL S4R_CDecoObjects_TestKindCells(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t kind, uint32_t pileFlag, uint32_t endBOffset); /* 0x40E730 (ret 0x14) */
int32_t CC_THISCALL S4R_CDecoObjects_RemoveCellObject(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t flag); /* 0x4105E0 (ret 0xC) */
int32_t CC_THISCALL S4R_CDecoObjects_RemoveCellObjectWithA4(game::simulation::CDecoObjects *self, int32_t x, int32_t y, uint32_t flag); /* 0x410690 (thiscall, three stack arguments, ret 0xC; a4 = 1) */
int CC_THISCALL S4R_CDecoObjects_CreateObjectMarkingKind(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int pooled); /* 0x40E920 (ret 0x14) */
int CC_THISCALL S4R_CDecoObjects_CreateObjectByteFlag(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int id, uint8_t pooledByte, void *stream); /* 0x40E9D0 (ret 0x1C) */
/* 0x410E90 (cdecl, one argument: the size; ret 0): a third copy of 0x40DCD0 (the same AllocBlock on the deco pool 0x682A38) */
void *CC_CDECL S4R_CDecoObjects_AllocBlock_410E90(int size);
int CC_THISCALL S4R_CDecoObjects_CreateObject(game::simulation::CDecoObjects *self, int x, int y, int kind, int variant, int pooled, int id, void *stream); /* 0x40EFD0 (ret 0x1C) */

#endif
