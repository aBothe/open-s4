/* game/ecosector/CEcoManager.hpp - CEcoManager (vtable 0x5F5264; RTTI ".?AVCEcoManager@@"; the interface IAIEcoManager has the
   vtable 0x5F53BC). Seventy-three vtable slots are rebuilt so far (0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 18, 19, 20, 29, 30, 41, 42, 49, 50, 53, 54, 55, 56, 57, 58, 59, 60, 61, 65, 52, 14, 16, 7, 15, 17, 22, 23, 24, 28, 36, 37, 38, 39, 40, 43, 31, 32, 33, 34, 35, 62, 64, 67, 68, 71, 72, 73, 74, 75, 77, 78, 79, 80, 82, 83, 84, 27, 47, 25, 26; slot 1 is the deleting destructor), and the destructor body (DtorBody, 0x4F76C0), the virtual slots forward to the static members that hold the bodies, and
   the hook thunks call those too. Slot 3 takes the object as its first stack argument and works on its per-player
   fields (the constants below; the layout of the object is not decoded beyond these). Slot 0 returns 2; slot 34 is a virtual call on its argument and a table lookup (the callee is not decoded); slots 32 and 33 read a field of their argument, a CEcoEntry (CEcoEntry.hpp: field8 at +0x08 and field4 at +0x04; the type's name and the rest of its layout are provisional). Slot 73 (0x4FAE40) returns a dword at +0x20 of the object that the global pointer 0xA32A04
   holds. Slot 74 (0x4FAE50) returns the word at 0x66E5C0 + index * 4, minus one. Slot 75 (0x4FAE70) stores two signed bytes of
   the table at 0x66E6EC + index * 4 (the first at +0, the second at +1) through two out pointers. The tables are constant data
   of the exe; their names are not known.
   Namespace game::ecosector. */
#ifndef S4R_CECOMANAGER_HPP
#define S4R_CECOMANAGER_HPP

#include "msvc6.h"
#include "engine/EvnEventType.hpp"
#include "game/ecosector/CEcoEntry.hpp"
#include "game/ecosector/CEcoPointerList.hpp"
#include "game/ecosector/CEcoRecordList.hpp"
#include "game/ecosector/CEcoTripleList.hpp"
#include "game/ecosector/IAIEcoManager.hpp"
#include "game/ecosector/LevelQuery.hpp"
#include "util/DwordVector.hpp"

namespace game::simulation {
class CBuilding;
}

namespace game::ecosector {
class CEcoSector;

class CEcoManager final : public IAIEcoManager {
public:
    /* the constructor of a sector's manager (0x4F7480, thiscall, ret 0xC) and the destructor body (0x4F76C0, ret 0) */
    CEcoManager(uint32_t sectorId, void *parent, void *items);
    ~CEcoManager() override;

    /* the vtable (0x5F5264) in slot order; the destructor is slot 1. Each one forwards to the body below. */
    virtual int32_t CC_STDCALL Slot0() const override;
    virtual uint32_t CC_STDCALL Slot2(uint32_t player, uint32_t x, uint32_t y) override;
    virtual uint32_t CC_STDCALL Slot3(uint32_t player) override;
    virtual bool CC_STDCALL Slot4(uint32_t player) override;
    virtual bool CC_STDCALL Slot5(uint32_t player, uint32_t arg) override;
    virtual CEcoRecord *CC_STDCALL Slot6(CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3) override;
    virtual uint32_t CC_STDCALL Slot7(uint32_t index, const void *centre, void *vector, uint32_t radius) override;
    virtual int32_t CC_STDCALL Slot8(uint32_t mode, uint32_t player, CEcoRecordList *records) override;
    virtual bool CC_STDCALL Slot9(uint32_t player, uint32_t x, uint32_t y) override;
    virtual bool CC_STDCALL Slot10(uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2) override;
    virtual uint32_t CC_STDCALL Slot11(int32_t argument, int32_t position) override;
    virtual uint32_t CC_STDCALL Slot12(int32_t x, int32_t y) const override;
    virtual uint8_t CC_STDCALL Slot13(uint32_t id, uint32_t *x, int32_t *y) const override;
    virtual uint32_t CC_STDCALL Slot14(uint32_t id, uint32_t value) const override;
    virtual uint32_t CC_STDCALL Slot15(uint32_t column, uint32_t selector) override;
    virtual uint32_t CC_STDCALL Slot16(uint32_t id, uint32_t value) const override;
    virtual uint32_t CC_STDCALL Slot17(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot18(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot19(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot20(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot21(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot22(uint32_t column) override;
    virtual uint32_t CC_STDCALL Slot23(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot24(uint32_t id) const override;
    virtual uint32_t CC_STDCALL Slot25(uint32_t buildingType, uint32_t x, uint32_t y) override;
    virtual uint32_t CC_STDCALL Slot26(uint32_t buildingId) override;
    virtual uint32_t CC_STDCALL Slot27(uint32_t value, uint32_t x, uint32_t y) const override;
    virtual uint32_t CC_STDCALL Slot28(uint32_t id) override;
    virtual bool CC_STDCALL Slot29(uint32_t first, uint32_t x, uint32_t y) override;
    virtual bool CC_STDCALL Slot30(uint32_t id, uint32_t *lowWord, uint32_t *highWord) const override;
    virtual int32_t CC_STDCALL Slot31(uint32_t offset) const override;
    virtual int32_t CC_STDCALL Slot32() const override;
    virtual int32_t CC_STDCALL Slot33() const override;
    virtual int32_t CC_STDCALL Slot34() const override;
    virtual int32_t CC_STDCALL Slot35(uint32_t offset) const override;
    virtual uint32_t CC_STDCALL Slot36(uint32_t argument) const override;
    virtual uint32_t CC_STDCALL Slot37(uint32_t argument) const override;
    virtual uint32_t CC_STDCALL Slot38(uint32_t argument) const override;
    virtual uint32_t CC_STDCALL Slot39(uint32_t kind) override;
    virtual uint32_t CC_STDCALL Slot40(uint32_t kind, void *vector) override;
    virtual uint32_t CC_STDCALL Slot41(int32_t value, uint32_t x, uint32_t y) const override;
    virtual uint32_t CC_STDCALL Slot42(int32_t value, uint32_t x, uint32_t y) const override;
    virtual uint8_t CC_STDCALL Slot43(uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY) override;
    virtual uint32_t CC_STDCALL Slot44(uint32_t kind, uint32_t x, uint32_t y) override;
    virtual uint32_t CC_STDCALL Slot45(uint32_t value, void *vector) override;
    virtual uint32_t CC_STDCALL Slot46(uint32_t value, void *vector) override;
    virtual uint32_t CC_STDCALL Slot47(uint32_t value, void *vector) override;
    virtual uint32_t CC_STDCALL Slot48(uint32_t value, void *vector) override;
    virtual bool CC_STDCALL Slot49(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot50(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot51(int32_t value, uint32_t x, uint32_t y, int32_t radius) const override;
    virtual bool CC_STDCALL Slot52(int32_t value, uint32_t x, uint32_t y, uint32_t radius) const override;
    virtual bool CC_STDCALL Slot53(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot54(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot55(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot56(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot57(uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot58(uint32_t x, uint32_t y) const override;
    virtual uint32_t CC_STDCALL Slot59(int32_t value, uint32_t x, uint32_t y) const override;
    virtual bool CC_STDCALL Slot60(int32_t value, uint32_t x, uint32_t y) const override;
    virtual uint32_t CC_STDCALL Slot61(int32_t value, uint32_t x, uint32_t y) const override;
    virtual int32_t CC_STDCALL Slot62(uint32_t player, CEcoTripleList *out) override;
    virtual uint32_t CC_STDCALL Slot63(uint32_t value, void *vector) override;
    virtual int32_t CC_STDCALL Slot64(util::DwordVector *out) override;
    virtual uint32_t CC_STDCALL Slot65(uint32_t x, uint32_t y) const override;
    virtual uint32_t CC_STDCALL Slot66(uint32_t player, uint32_t targetLevel, const LevelQuery *query, CEcoRecord *out) const override;
    virtual int32_t CC_STDCALL Slot67(uint32_t first, uint32_t second, uint32_t third) override;
    virtual int32_t CC_STDCALL Slot68(uint32_t first, uint32_t second, uint32_t third) override;
    virtual uint32_t CC_STDCALL Slot69(uint32_t buildingId) override;
    virtual uint32_t CC_STDCALL Slot70(uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6) override;
    virtual uint32_t CC_STDCALL Slot71() override;
    virtual uint32_t CC_STDCALL Slot72() override;
    virtual int32_t CC_STDCALL Slot73() const override;
    virtual int32_t CC_THISCALL Slot74(uint32_t index) const override;
    virtual void CC_THISCALL Slot75(uint32_t index, int32_t *first, int32_t *second) const override;
    virtual uint8_t CC_THISCALL Slot76(uint32_t id) override;
    virtual uint32_t CC_THISCALL Slot77() const override;
    virtual uint32_t CC_THISCALL Slot78(int32_t value) override;
    virtual uint32_t CC_THISCALL Slot79() const override;
    virtual uint32_t CC_THISCALL Slot80(int32_t value) override;
    virtual uint32_t CC_THISCALL Slot81(uint32_t id, uint32_t key) const override;
    virtual void *CC_STDCALL Slot82() const override;
    virtual int32_t CC_STDCALL Slot83() const override;
    virtual int32_t CC_STDCALL Slot84() const override;

    /* the per-player fields slot 3 reads and writes, by offset from the object (the object's layout is not decoded): the bytes
       are indexed by the player (stride 1), the dwords by player * 4. Named here so the body has no raw offsets. */
    static const uint32_t kPlayerBlockStride = 0x200;
    static const uint32_t kEntryVectorHeaderStride = 0x10;
    static const uint32_t kEntry24Size = 0x24;          /* the entries of that vector */

    static const uint32_t kPlayerCount = 0x53;          /* players: the per-player loops and the arrays of the destructor body */
    static const uint32_t kSubArrayC_Size = 0xA10;

    static uint32_t Slot2(void *object, uint32_t player, uint32_t x, uint32_t y); /* 0x4F7860 (slot 2, ret 0x10; returns 2) */
    static uint32_t Slot3(void *object, uint32_t player);                         /* 0x4F77B0 (slot 3, ret 8) */
    static bool Slot5(void *object, uint32_t player, uint32_t arg);               /* 0x4F7C80 (slot 5, ret 0xC) */
    static bool ClearPlayer(void *object, uint32_t player);                       /* 0x4F7B30 (slot 4, ret 8) */
    static int32_t Constant2();                                                   /* 0x4F7790 (slot 0, ret 4) */
    /* 0x4FBBB0 (stdcall, one stack argument: the kind-8 entry; ret 4; the original overwrites ecx before reading it, so it is not a
       this): the high word of the first dword of the 20-byte record 0x9040FC + 20 * id, where id is the word at 0x681DFC[tile] and tile
       is the entry's packed position at +0x4C (y * map width + x). */
    static uint32_t EntryRecordHighWord(const game::simulation::CBuilding *entry);
    static int32_t Lookup48(const void *object);                                  /* 0x4F9140 (slot 34, ret 4) */
    static int32_t Lookup83(const void *object, uint32_t offset, uint32_t table); /* 0x4F9100 (slot 31), 0x4F9160 (slot 35), ret 8 */
    static bool PairBoundsTest(void *object, uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2); /* 0x4F8640 (slot 10, ret 0x14) */
    /* 0x4F7130 (thiscall, two stack arguments: row, column; ret 8; uses this): the 5-byte entry of the table in this object,
       this + 5 * (column + 83 * row); a row of 5 or more gives null. PairBoundsTest calls it directly. */
    uint8_t *TableEntry(uint32_t row, uint32_t column);
    /* 0x4F7190 (thiscall on the singleton, two stack arguments: row, column; ret 8; uses this): a row below 5 (a signed
       compare) gives the byte at this + 0xB5A + (column + 83 * row); a row of 5 or more gives 0. Slot 15 calls it directly
       (not a vtable slot). */
    uint32_t TableByteB5A(int32_t row, uint32_t column) const;
    /* 0x4F71C0 (thiscall, two stack arguments: row, column; ret 8; uses this): the same as TableByteB5A with the table at +0xCF9 */
    uint32_t TableByteCF9(int32_t row, uint32_t column) const;
    /* 0x4F71F0 (thiscall, two stack arguments: row, column; ret 8; uses this): the same as TableByteB5A with the table at +0xE98 */
    uint32_t TableByteE98(int32_t row, uint32_t column) const;
    /* the singleton pointer at 0x7D27FC: the object that 0x4F70D0 returns (the table entries are read from it) */
    static CEcoManager *&SingletonSlot() { static CEcoManager *singleton{}; return singleton; }
    /* the live count at 0x7D2804 (the destructor body decrements it through 0x4FAEE0) */
    static uint32_t &LiveCount() { static uint32_t count{}; return count; }
    /* 0x4F70C0 (cdecl, no arguments; ret 0): clears the singleton pointer (0x7D27FC); the object is not freed here */
    static void ClearSingleton();
    /* 0x4F70A0 (thiscall, no arguments; ret 0; returns this in eax): the constructor on a block. It stores this in the singleton
       slot (0x7D27FC), then runs the three table initialisers InitEntryTable, InitWordCounts and InitByteTableB5A. */
    CEcoManager *Construct();
    /* 0x4F7220 (thiscall, no arguments; ret 0): the 5-byte entries of the table (TableEntry) for the rows 0 to 4 and the columns 1 to 82:
       entry (column, row) gets the five bytes at 0x68D334 + 0x350 * (column - 1 + 83 * row) of the exe's constant data. */
    void InitEntryTable();
    /* 0x4F7280 (thiscall, no arguments; ret 0): for the rows 0 to 4 and the columns 1 to 82, the word at +0x81C + 2 * (column + 83 * row)
       gets the number of set bits of the dwords between the two pointers stored at 0x68D5D8 + 0x350 * (column - 1 + 83 * row) - 4 (begin)
       and at that address (end). */
    void InitWordCounts();
    /* 0x4F7330 (thiscall, no arguments; ret 0): for the rows 0 to 4 and the columns 1 to 82, three bytes are copied from the record at
       0x68D302 + 0x350 * (column - 1 + 83 * row): its byte 1 goes to +0xB5A + (column + 83 * row) (TableByteB5A), its byte 0 to
       +0xCF9 + (column + 83 * row) and its byte 2 to +0xE98 + (column + 83 * row). */
    void InitByteTableB5A();
    /* 0x4F70D0 (cdecl, no arguments; ret 0): the singleton, created when the pointer is null (operator new of 0x1038 bytes, then the
       constructor 0x4F70A0 (Construct), which stores the singleton itself); returns the pointer at 0x7D27FC. The SEH frame that guards the
       constructor is not reproduced: it only frees the block when the constructor throws. */
    static CEcoManager *Singleton();
    /* 0x4F7410 (stdcall, three stack arguments: the sector id, the parent (an opaque pointer), the item vector; ret 0xC; the callee does
       not read ecx): operator new of 0x3FE60 bytes, then the constructor (0x4F7480, thiscall, the block as this, the same
       three arguments). Returns the constructed block, or null when the allocation fails. Used by CAIEcoSectorAIEx::Construct. */
    static CEcoManager *Create(uint32_t sectorId, void *parent, void *items);
    /* 0x4FAEE0 (cdecl, no arguments; ret 0): the live count goes down by one; the new count is returned (eax) */
    static uint32_t DecrementLiveCount();
    static bool Slot9(void *object, uint32_t player, uint32_t x, uint32_t y);                     /* 0x4F85F0 (slot 9, ret 0x10) */
    static uint32_t Slot18(const void *object, uint32_t id);                                      /* 0x4F89F0 (slot 18, ret 8) */
    static uint32_t Slot20(const void *object, uint32_t id);                                      /* 0x4F89D0 (slot 20, ret 8) */
    static uint32_t Slot19(const void *object, uint32_t id);                                      /* 0x4F89A0 (slot 19, ret 8) */
    static uint32_t Slot41(const void *object, int32_t value, uint32_t x, uint32_t y);            /* 0x4F9330 (slot 41, ret 0x10) */
    /* one element of the vector that Slot46 fills: 12 bytes, written by the original at these offsets (the pad byte is never written) */
    struct CellRecord {
        uint32_t value;    /* +0: the value the record was made for */
        uint16_t result;   /* +4: the low word of the second Slot42 result */
        uint16_t x;        /* +6: the cell's x (low byte of the packed cell) */
        uint16_t y;        /* +8: the cell's y (high byte of the packed cell) */
        uint8_t flag;      /* +0xA: always 1 */
        uint8_t pad;       /* +0xB */
    };
    static_assert(sizeof(CellRecord) == 12, "CellRecord is 12 bytes");
    /* slots 41, 42 and 61: the cell tests of the flood fill and the grid scan */
    using CellTest = uint32_t (CC_STDCALL CEcoManager::*)(int32_t value, uint32_t x, uint32_t y) const;
    static uint32_t Slot46(void *object, uint32_t value, void *vector); /* 0x4F97F0 (slot 46, stdcall, ret 0xC): the flood fill that fills the vector */
    static uint32_t Slot44(void *object, uint32_t kind, uint32_t x, uint32_t y); /* 0x4F9570 (slot 44, stdcall, ret 0x10): the 16 by 16 flag walk of slots 49 and 59 */
    static uint32_t Slot45(void *object, uint32_t value, void *vector); /* 0x4F9670 (slot 45, stdcall, ret 0xC): the same flood fill, testing through slot 41 */
    static uint32_t Slot48(void *object, uint32_t value, void *vector); /* 0x4F9B10 (slot 48, stdcall, ret 0xC): the grid scan that fills the vector through slot 42 and CellRecord */
    static uint32_t Slot63(void *object, uint32_t value, void *vector); /* 0x4FA4B0 (slot 63, stdcall, ret 0xC): the grid scan of slot 48 without the entry check, testing through slot 61 */
    static uint32_t Slot47(void *object, uint32_t value, void *vector); /* 0x4F9950 (slot 47, stdcall, ret 0xC): the grid scan of slot 48, testing through slot 41 */
    /* the grid scan of slots 47, 48 and 63: testSlotOffset is the vtable offset of the test (0xA4 for slot 41, 0xA8 for slot 42, 0xF4 for slot 61) and insertAddress the vector insert */
    static uint32_t ScanCellGrid(void *object, uint32_t value, void *vector, CellTest testSlot, uint32_t insertAddress);
    /* the shared body of slots 45 and 46: testSlotOffset is the vtable offset of the object's test (0xA4 for slot 41, 0xA8 for slot 42) */
    static uint32_t FillCellVector(void *object, uint32_t value, void *vector, CellTest testSlot);
    static uint32_t Slot42(const void *object, int32_t value, uint32_t x, uint32_t y);            /* 0x4F9390 (slot 42, ret 0x10) */
    static uint32_t CellRecordWord(uint32_t tableBase, int32_t value, uint32_t x, uint32_t y);    /* shared by slots 41 and 42 */
    static bool Slot53(const void *object, uint32_t x, uint32_t y);           /* 0x4FA030 (slot 53, ret 0xC) */
    static bool Slot54(const void *object, uint32_t x, uint32_t y);           /* 0x4FA070 (slot 54, ret 0xC) */
    static bool Slot55(const void *object, uint32_t x, uint32_t y);           /* 0x4FA0B0 (slot 55, ret 0xC) */
    static bool Slot56(const void *object, uint32_t x, uint32_t y);           /* 0x4FA0F0 (slot 56, ret 0xC) */
    static bool Slot57(const void *object, uint32_t x, uint32_t y);           /* 0x4FA130 (slot 57, ret 0xC) */
    static bool Slot58(const void *object, uint32_t x, uint32_t y);           /* 0x4FA170 (slot 58, ret 0xC) */
    static bool CellRecordBit(uint32_t fieldAddress, uint32_t bit, uint32_t x, uint32_t y);     /* shared by slots 53 to 58 */
    static uint32_t Slot61(const void *object, int32_t value, uint32_t x, uint32_t y);            /* 0x4FA300 (slot 61, ret 0x10) */
    static bool Slot60(const void *object, int32_t value, uint32_t x, uint32_t y);               /* 0x4FA200 (slot 60, ret 0x10) */
    static uint32_t Slot59(const void *object, int32_t value, uint32_t x, uint32_t y);            /* 0x4FA1B0 (slot 59, ret 0x10) */
    static uint32_t Slot65(const void *object, uint32_t x, uint32_t y);                           /* 0x4FA770 (slot 65, ret 0xC) */
    /* the query slot 66 takes: the cell (x, y) and the level it is asked for (at +0x0C); the dword at +0x08 is not read */
    using LevelQuery = game::ecosector::LevelQuery;
    static uint32_t Slot66(const void *object, uint32_t player, uint32_t targetLevel, const LevelQuery *query, game::ecosector::CEcoRecord *out); /* 0x4FA7F0 (slot 66, stdcall, five stack arguments, ret 0x14) */
    static uint32_t Slot37(const void *record, uint32_t argument);                                /* 0x4F91C0 (slot 37, ret 8) */
    static uint32_t Slot38(const void *record, uint32_t argument);                                /* 0x4F91E0 (slot 38, ret 8) */
    static uint32_t Slot36(const void *record, uint32_t argument);                                /* 0x4F91A0 (slot 36, ret 8) */
    static uint32_t Slot24(uint32_t unused, uint32_t id);                                         /* 0x4F8AA0 (slot 24, ret 8) */
    /* slots 39 and 40 use this (ecx is passed to their vtable call); the object of kind 8 for an id is static */
    static uint32_t Slot40(void *object, uint32_t kind, void *vector);                                   /* 0x4F9270 (slot 40, ret 0xC) */
    static uint32_t Slot39(void *object, uint32_t kind);                                                 /* 0x4F9200 (slot 39, ret 8) */
    static const game::simulation::CBuilding *KindEightObject(uint32_t id);
    static uint8_t Slot43(void *object, uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY); /* 0x4F93F0 (slot 43, stdcall, ret 0x18) */
    static uint32_t Slot7(void *manager, uint32_t index, const void *centre, void *vector, uint32_t radius); /* 0x4F7E00 (slot 7, stdcall, ret 0x14) */
    /* 0x4F7F20 (slot 6, stdcall, seven stack arguments: the object, out, targetLevel, player, id1, id2, id3; ret 0x1C; returns out).
       The name is a guess: the record of the average cell of up to three objects (ids; -1 is absent), see
       CEcoManager_RecordNearObjects.cpp. Slots 13 and 66 of the object are called virtually. */
    static CEcoRecord *RecordNearObjects(void *object, CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3);
    static uint32_t Slot15(void *object, uint32_t column, uint32_t selector);                       /* 0x4F8890 (slot 15, ret 0xC) */
    static uint32_t Slot22(void *object, uint32_t column);                                          /* 0x4F8A30 (slot 22, ret 8) */
    static uint32_t Slot21(uint32_t unused, uint32_t id);                                         /* 0x4F8A10 (slot 21, ret 8) */
    static uint32_t Slot71(void *object);                                                         /* 0x4FAE00 (slot 71, ret 4) */
    static uint32_t Slot72(void *object);                                                         /* 0x4FAE20 (slot 72, ret 4) */
    static uint32_t Slot28(void *object, uint32_t id);                                            /* 0x4F8CB0 (slot 28, ret 8) */
    static uint32_t Slot16(uint32_t unused, uint32_t id, uint32_t value);                         /* 0x4F8910 (slot 16, ret 0xC) */
    static uint32_t Slot14(uint32_t unused, uint32_t id, uint32_t value);                         /* 0x4F8840 (slot 14, ret 0xC) */
    static uint32_t Slot17(uint32_t unused, uint32_t id);                                         /* 0x4F8970 (slot 17, ret 8) */
    static uint32_t Slot23(uint32_t unused, uint32_t id);                                         /* 0x4F8A70 (slot 23, ret 8) */
    /* 0x4F8E10 (slot 30, stdcall, four stack arguments, the first unused; ret 0x10): zeroes the two out dwords, then stores the low
       word of the object's dword at +0x50 in *lowWord and its high word, signed, in *highWord; returns true. The original does not
       check for a missing object (the table entry is read as it is). */
    static bool Slot30(uint32_t unused, uint32_t id, uint32_t *lowWord, uint32_t *highWord);
    /* 0x4F8E50 (slot 27, stdcall, four stack arguments: the object, value, x and y; ret 0x10): the count of the neighbour cells of (x, y)
       that the value selects (values 11, 35, 36 and 82 count; any other value gives 0); the calls and the tables are as the original's */
    static uint32_t Slot27(const void *object, uint32_t value, uint32_t x, uint32_t y);
    static uint32_t RoleSumForKey(uint32_t id, uint32_t key);                                           /* 0x4FAEA0 (slot 81, stdcall, ret 8): the role of a building object, through 0x43AE10 */
    static bool Slot52(const void *object, int32_t value, uint32_t x, uint32_t y, uint32_t radius);  /* 0x4F9F20 (slot 52, ret 0x14) */
    static void *Slot82(uint32_t argument);                                                       /* 0x4FBF20 (slot 82, ret 4): GetConfig */
    static bool Slot49(const void *object, uint32_t x, uint32_t y);                                /* 0x4F9CD0 (slot 49, ret 0xC) */
    static bool Slot51(const void *object, int32_t value, uint32_t x, uint32_t y, int32_t radius); /* 0x4F9DB0 (slot 51, ret 0x14): the circle search of the cell records */
    static bool Slot50(const void *object, uint32_t x, uint32_t y);                                /* 0x4F9D30 (slot 50, ret 0xC) */
    static bool Slot29(void *object, uint32_t first, uint32_t x, uint32_t y);                    /* 0x4F8CF0 (slot 29, ret 0x10): a command post, event 0x1389 */
    static int32_t Field4Of(const CEcoEntry *entry);                                /* 0x4F77A0 (slot 33, ret 4) */
    static int32_t Field8Of(const CEcoEntry *entry);                                /* 0x4FBB60 (slot 32, ret 4) */
    static int32_t Field3FE58Of(const void *object);                                /* 0x4FBF30 (slot 83, ret 4) */
    static int32_t Field3FE5COf(const void *object);                                /* 0x4FBF40 (slot 84, ret 4) */
    static const uint32_t kIndexField = 0x4;             /* dword at +4 of the object: an index into CEcoSectorManager::slots (slots 77 and 79; not named further) */
    const CEcoSector *IndexedEntry() const;                 /* the entry that kIndexField selects (shared by slots 77 and 79) */
    uint32_t Word20OfIndexedEntry() const;               /* 0x4FBCC0 (slot 77, ret 0) */
    uint32_t Byte1EOfIndexedEntry() const;               /* 0x4FBD10 (slot 79, ret 0) */
    uint32_t SetByte1EOfIndexedEntry(int32_t value);     /* 0x4FBD20 (slot 80, ret 4): the setter on (value - Byte1EOfIndexedEntry()) */
    uint32_t SetWord20OfIndexedEntry(int32_t value);     /* 0x4FBCE0 (slot 78, ret 4): CEcoSector::StepMode(1, value - Word20OfIndexedEntry()) (mode 1 clamps the word at +0x20 to 5..0x3E7 and to the word at +0x26; returns 1 when it clamps to 5 or 0x3E7, else that bound) */
    static const uint32_t kSectorChainHeadOffset = 8;      /* slot 11 reads the head id at +8 of the record; 0x51D1E0 reads it at +0 */
    static uint32_t FindObjectInSector(void *visitor, int32_t arg2, int32_t pos); /* 0x4F8720 (slot 11, ret 0xC, static: ecx is not read) */
    static uint8_t TryGetObjectPosition(uint32_t unusedArg, uint32_t id, uint32_t *x, int32_t *y); /* 0x4F87E0 (slot 13, ret 0x10, static; the first stack argument is not read) */
    static uint32_t ObjectAtCell(uint32_t unusedArg, int32_t x, int32_t y); /* 0x4F87A0 (slot 12, ret 0xC, static; the first stack argument is not read) */
    static inline const char *const kSwitchBuildingStatusText = "CEcoManager::SwitchBuildingStatus(): player %i, eco-sector %i, building id %i"; /* the message text "CEcoManager::SwitchBuildingStatus(): player %i, eco-sector %i, building id %i" */
    static inline const uint32_t kEventLogicVtableGlobal = 0x005C10ACu; /* the vtable address of CEvn_Logic, stored as the event's first dword */
    static const uint32_t kSwitchBuildingEventId = engine::EvnEventType::kSwitchBuildingStatus; /* the event id slot 69 posts */
    static const uint32_t kNodeLinkOffset = 0x18;               /* the offset of the sender link in the node */
    static inline const char *const kConstructBuildingText = "CEcoManager::ConstructBuilding(): player %i, eco-sector %i, building type %i, position (%i, %i)"; /* "CEcoManager::ConstructBuilding(): player %i, eco-sector %i, building type %i, position (%i, %i)" */
    static inline const char *const kDestroyBuildingText = "CEcoManager::DestroyBuilding(): player %i, eco-sector %i, building id %i";    /* "CEcoManager::DestroyBuilding(): player %i, eco-sector %i, building id %i" */
    static const uint32_t kConstructBuildingEventId = engine::EvnEventType::kConstructBuilding; /* the event id slot 25 posts */
    static const uint32_t kDestroyBuildingEventId = engine::EvnEventType::kDestroyBuilding; /* the event id slot 26 posts */

    /* one message of the debug log ring: the text address and three dwords (the first is the player, the second the sector, the third the building id) */
    struct DebugLogEntry {
        uint32_t textAddress;
        uint32_t first;
        uint32_t second;
        uint32_t third;
        uint32_t unused[2];
    };
    static_assert(sizeof(DebugLogEntry) == 24, "a debug log entry is 24 bytes");
    /* the debug log ring: the next index to write, a header dword, then the entries */
    struct DebugLogRing {
        int32_t next;
        uint32_t header;
        DebugLogEntry entries[0x800];
    };
    static_assert(sizeof(DebugLogRing) == 8 + 24 * 0x800, "the debug log ring is 8 bytes of header and 0x800 entries");
    /* the request slot 69 takes: a vtable (slot 0x80 is called on it), the eco-sector id, and the player id */
    struct SectorStatusRequest {
        void *vtable;
        uint32_t sector;
        uint32_t player;
    };
    static uint32_t Slot69(SectorStatusRequest *request, uint32_t buildingId); /* 0x4FABC0 (slot 69, stdcall, ret 8) */
    static inline const char *const kSendNetMessageText = "CEcoManager::SendNetMessage(): player %i, eco-sector %i";     /* the message text "CEcoManager::SendNetMessage(): player %i, eco-sector %i" */
    static const uint32_t kNetMessageId = 0x13A3;               /* the message id slot 70 packs its third and fourth arguments for */
    static DebugLogEntry *NextDebugLogEntry();                  /* the next debug log entry, or null when the ring's index is negative */
    static uint32_t NodeLinkValue();                            /* the value the sender node's link points to, or 0 */
    static void PostLogicEvent(uint32_t *block);                /* posts an event block to the global event engine */
    /* the target slot 76 compares against: the sector is the dword at +4 (the dword at +0 is not read) */
    struct SectorTarget {
        uint32_t unused;
        uint32_t sector;
    };
    static_assert(sizeof(SectorTarget) == 8, "a sector target is 8 bytes");
    static uint8_t Slot76(SectorTarget *target, uint32_t id); /* 0x4FBC70 (slot 76, thiscall, ret 4) */
    static const uint32_t kChainFlagMask = 0x08000000;
    static uint32_t Slot70(SectorStatusRequest *request, uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6); /* 0x4FACA0 (slot 70, stdcall, ret 0x18) */
    /* 0x4F8AD0 (slot 25, stdcall, four stack arguments: the request, the building type, x and y; ret 0x10): ConstructBuilding. The
       ecx the original loads for its vtable call is not reproduced (a stdcall callee does not read it). Returns 0. */
    static uint32_t Slot25(SectorStatusRequest *request, uint32_t buildingType, uint32_t x, uint32_t y);
    /* 0x4F8BD0 (slot 26, stdcall, two stack arguments: the request and the building id; ret 8): DestroyBuilding. Same shape as slot 25. */
    static uint32_t Slot26(SectorStatusRequest *request, uint32_t buildingId);
    static int32_t Field20OfGlobalObject();                                       /* 0x4FAE40 (slot 73, ret 4) */
    static int32_t WordTableMinusOne(uint32_t index);                             /* 0x4FAE50 (slot 74, ret 4) */
    static void    ByteTablePair(uint32_t index, int32_t *first, int32_t *second); /* 0x4FAE70 (slot 75, ret 0xC) */
    static CEcoPointerList *PointerListOf(const CEcoManager *manager, uint32_t player); /* the list at kDwordTable10 + player * 4 (read by slot 8) */
    static int32_t Slot62(void *source, uint32_t player, game::ecosector::CEcoTripleList *out); /* 0x4FA350 (slot 62, ret 0xC): the flood fill into out; returns its element count */
    static int32_t PostCommand(void *source, uint32_t first, uint32_t second, uint32_t third, const char *format, unsigned eventType); /* the body of slots 67 and 68 (ret 0x10): trace entry, player probe, the command event sent to the session; returns 0 */
    static void TraceCommand(const char *format, void *source, uint32_t first, uint32_t second, uint32_t third); /* the trace entry of the command posts (PostCommand, slot 29) */
    static int32_t Slot67(void *source, uint32_t first, uint32_t second, uint32_t third); /* 0x4FA9A0 (slot 67, ret 0x10): PostCommand with format 0x65E090, event 0x13A9 */
    static int32_t Slot68(void *source, uint32_t first, uint32_t second, uint32_t third); /* 0x4FAAB0 (slot 68, ret 0x10): PostCommand with format 0x65E0F0, event 0x13B7 */
    static int32_t Slot64(void *source, util::DwordVector *out); /* 0x4FA650 (slot 64, ret 8): flood fill of the cells the source keeps into out (dwords); returns its element count */
    static int32_t CollectRecords(CEcoManager *manager, uint32_t mode, uint32_t player, CEcoRecordList *records); /* 0x4F7CB0 (slot 8, four stack arguments, ret 0x10; ecx is not read) */
    static const uint32_t kRecordChainEndFlag = 0x08000000; /* bit in the first dword of a record: the walk stops there with false */
    uint32_t StepSiteSearch(uint32_t kind, uint32_t *kindDword); /* 0x4FAEF0 (thiscall on the object; ret 8): see CEcoManager_SiteSearch.cpp */
    uint32_t TableWord81C(int32_t row, uint32_t column) const;  /* 0x4F7160 (thiscall on the singleton; ret 8) */
    bool RecordChainHasOwner(uint32_t recordId) const;   /* 0x4FBAD0 (thiscall: this is ecx, the id is the one stack argument, ret 4): compares the owner of the chain's records with this object's kIndexField */
    int32_t ObjectKindIsNotThree() const;                /* 0x4FBB70 (thiscall: this is ecx, ret 0): 0 when this object's vtable slot 0x88 returns 3, else 1 */
    /* 0x4FBBE0 (thiscall: this is ecx, two stack arguments x and y; ret 8; returns bool; name is a guess): the block (y << 6) + x has
       its head record in the word at 0x83DC2C + 4 * block, and the chain runs through the next id (+0x0E). A record whose eco sector
       (+0x06) equals this object's kIndexField has a link list (+0x10: a count byte, then the words from +4). True when one of the
       records those words name has bit 0x04000000 in its flags; false otherwise. */
    bool BlockHasFlaggedRecord(uint32_t x, uint32_t y) const;
    /* 0x4FB6A0 (thiscall: this is ecx, four stack arguments: the kind (the caller's player), xx, yy and a value that is never read;
       ret 0x10; returns bool): whether the cell (xx, yy) suits the kind. See CEcoManager.cpp for the cases. The name is a guess. */
    bool CellSuitsKind(uint32_t kind, uint32_t xx, uint32_t yy, uint32_t unusedValue) const;

private:
    /* the fields behind the vptr, reached by offset from the object */
    uint8_t storage[0x3FE60 - sizeof(void *)];
};
static_assert(sizeof(CEcoManager) == 0x3FE60, "a sector's eco manager is 0x3FE60 bytes");
}

/* hook entry points (thiscall, with the stack arguments of each slot) */
int32_t CC_THISCALL S4R_CEcoManager_Slot0(game::ecosector::CEcoManager *self, uint32_t unused);
uint32_t CC_THISCALL S4R_EntryChainSum49A960(uint8_t *self, uint32_t index); /* 0x49A960 (entry type not named yet) */
int32_t CC_THISCALL S4R_EntryLookup49BEB0(uint8_t *self, uint32_t key); /* 0x49BEB0 (entry type not named yet) */
uint8_t *CC_THISCALL S4R_CEcoManager_TableEntry(game::ecosector::CEcoManager *self, uint32_t row, uint32_t column); /* 0x4F7130 (ret 8, not a vtable slot) */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteB5A(game::ecosector::CEcoManager *self, int32_t row, uint32_t column); /* 0x4F7190 (ret 8, not a vtable slot) */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteCF9(game::ecosector::CEcoManager *self, int32_t row, uint32_t column); /* 0x4F71C0 (ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_TableByteE98(game::ecosector::CEcoManager *self, int32_t row, uint32_t column); /* 0x4F71F0 (ret 8) */
game::ecosector::CEcoManager *CC_THISCALL S4R_CEcoManager_Construct(game::ecosector::CEcoManager *self); /* 0x4F70A0 (thiscall, ret 0; returns self) */
game::ecosector::CEcoManager *CC_THISCALL S4R_CEcoManager_ConstructSector(game::ecosector::CEcoManager *self, uint32_t sectorId, void *parent,
                                                                          void *items); /* 0x4F7480 (thiscall, ret 0xC; returns self) */
void CC_THISCALL S4R_CEcoManager_InitEntryTable(game::ecosector::CEcoManager *self); /* 0x4F7220 (thiscall, ret 0) */
void CC_THISCALL S4R_CEcoManager_InitWordCounts(game::ecosector::CEcoManager *self); /* 0x4F7280 (thiscall, ret 0) */
void CC_THISCALL S4R_CEcoManager_InitByteTableB5A(game::ecosector::CEcoManager *self); /* 0x4F7330 (thiscall, ret 0) */
void CC_CDECL S4R_CEcoManager_ClearSingleton(); /* 0x4F70C0 (cdecl, ret 0) */
game::ecosector::CEcoManager *CC_CDECL S4R_CEcoManager_Singleton(); /* 0x4F70D0 (cdecl, ret 0) */
game::ecosector::CEcoManager *CC_STDCALL S4R_CEcoManager_Create(uint32_t sectorId, void *parent, void *items); /* 0x4F7410 (stdcall, ret 0xC) */
uint32_t CC_CDECL S4R_CEcoManager_DecrementLiveCount(); /* 0x4FAEE0 (cdecl, ret 0) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot2(game::ecosector::CEcoManager *self, void *object, uint32_t player, uint32_t x, uint32_t y); /* 0x4F7860 (slot 2, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot3(game::ecosector::CEcoManager *self, void *object, uint32_t player); /* 0x4F77B0 (slot 3, ret 8) */
bool CC_THISCALL S4R_CEcoManager_Slot5(game::ecosector::CEcoManager *self, void *object, uint32_t player, uint32_t arg); /* 0x4F7C80 (slot 5, ret 0xC) */
void *CC_THISCALL S4R_CEcoManager_DeletingDtor(game::ecosector::CEcoManager *self, uint32_t flags); /* 0x4F75D0 (slot 1, ret 4) */
void *CC_THISCALL S4R_CEcoManager_BaseDeletingDtor(game::ecosector::CEcoManager *self, uint32_t flags); /* 0x4F75B0 (IAIEcoManager slot 1, ret 4) */
bool CC_THISCALL S4R_CEcoManager_ClearPlayer(game::ecosector::CEcoManager *self, void *object, uint32_t player); /* 0x4F7B30 (slot 4, ret 8) */
int32_t CC_THISCALL S4R_CEcoManager_Slot34(game::ecosector::CEcoManager *self, const void *object);
bool CC_THISCALL S4R_CEcoManager_Slot9(game::ecosector::CEcoManager *self, void *object, uint32_t player, uint32_t x, uint32_t y); /* 0x4F85F0 (slot 9, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot18(game::ecosector::CEcoManager *self, const void *object, uint32_t id); /* 0x4F89F0 (slot 18, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot20(game::ecosector::CEcoManager *self, const void *object, uint32_t id); /* 0x4F89D0 (slot 20, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot19(game::ecosector::CEcoManager *self, const void *object, uint32_t id); /* 0x4F89A0 (slot 19, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot41(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y); /* 0x4F9330 (slot 41, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot42(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y); /* 0x4F9390 (slot 42, ret 0x10) */
bool CC_THISCALL S4R_CEcoManager_Slot53(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA030 (slot 53, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot54(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA070 (slot 54, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot55(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA0B0 (slot 55, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot56(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA0F0 (slot 56, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot57(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA130 (slot 57, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot58(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA170 (slot 58, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot61(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y); /* 0x4FA300 (slot 61, ret 0x10) */
bool CC_THISCALL S4R_CEcoManager_Slot60(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y); /* 0x4FA200 (slot 60, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot59(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y); /* 0x4FA1B0 (slot 59, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot65(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4FA770 (slot 65, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot66(game::ecosector::CEcoManager *self, const void *object, uint32_t player, uint32_t targetLevel, const game::ecosector::CEcoManager::LevelQuery *query, game::ecosector::CEcoRecord *out); /* 0x4FA7F0 (slot 66, stdcall, ret 0x14) */
void *CC_THISCALL S4R_CEcoManager_Slot82(game::ecosector::CEcoManager *self, uint32_t argument); /* 0x4FBF20 (slot 82, ret 4) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot37(game::ecosector::CEcoManager *self, const void *record, uint32_t argument); /* 0x4F91C0 (slot 37, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot38(game::ecosector::CEcoManager *self, const void *record, uint32_t argument); /* 0x4F91E0 (slot 38, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot36(game::ecosector::CEcoManager *self, const void *record, uint32_t argument); /* 0x4F91A0 (slot 36, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot24(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id); /* 0x4F8AA0 (slot 24, ret 8) */
uint32_t CC_STDCALL S4R_CEcoManager_EntryRecordHighWord(const game::simulation::CBuilding *entry); /* 0x4FBBB0 (stdcall, ret 4) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot40(game::ecosector::CEcoManager *self, void *object, uint32_t kind, void *vector); /* 0x4F9270 (slot 40, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot39(game::ecosector::CEcoManager *self, void *object, uint32_t kind); /* 0x4F9200 (slot 39, ret 8) */
uint8_t CC_THISCALL S4R_CEcoManager_Slot76(void *target, uint32_t id); /* 0x4FBC70 (slot 76, thiscall, ret 4) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot70(void *request, uint32_t messageId, uint32_t wParam, uint32_t lParam, uint32_t arg5, uint32_t arg6); /* 0x4FACA0 (slot 70, stdcall, ret 0x18) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot69(void *request, uint32_t buildingId); /* 0x4FABC0 (slot 69, stdcall, ret 8) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot25(void *request, uint32_t buildingType, uint32_t x, uint32_t y); /* 0x4F8AD0 (slot 25, stdcall, ret 0x10) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot26(void *request, uint32_t buildingId); /* 0x4F8BD0 (slot 26, stdcall, ret 8) */
uint8_t CC_STDCALL S4R_CEcoManager_Slot43(void *object, uint32_t kind, uint32_t cellX, uint32_t cellY, int32_t *outX, int32_t *outY); /* 0x4F93F0 (slot 43, stdcall, ret 0x18) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot46(void *object, uint32_t value, void *vector); /* 0x4F97F0 (slot 46, stdcall, ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot44(void *object, uint32_t kind, uint32_t x, uint32_t y); /* 0x4F9570 (slot 44, stdcall, ret 0x10) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot45(void *object, uint32_t value, void *vector); /* 0x4F9670 (slot 45, stdcall, ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot48(void *object, uint32_t value, void *vector); /* 0x4F9B10 (slot 48, stdcall, ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot63(void *object, uint32_t value, void *vector); /* 0x4FA4B0 (slot 63, stdcall, ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot47(void *object, uint32_t value, void *vector); /* 0x4F9950 (slot 47, stdcall, ret 0xC) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot27(const void *object, uint32_t value, uint32_t x, uint32_t y); /* 0x4F8E50 (slot 27, stdcall, ret 0x10) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot7(void *manager, uint32_t index, const void *centre, void *vector, uint32_t radius); /* 0x4F7E00 (slot 7, stdcall, ret 0x14) */
game::ecosector::CEcoRecord *CC_STDCALL S4R_CEcoManager_RecordNearObjects(void *object, game::ecosector::CEcoRecord *out, uint32_t targetLevel, uint32_t player, uint32_t id1, uint32_t id2, uint32_t id3); /* 0x4F7F20 (slot 6, stdcall, ret 0x1C; returns out) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot15(game::ecosector::CEcoManager *self, void *object, uint32_t column, uint32_t selector); /* 0x4F8890 (slot 15, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot21(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id); /* 0x4F8A10 (slot 21, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot22(game::ecosector::CEcoManager *self, void *object, uint32_t column); /* 0x4F8A30 (slot 22, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot71(game::ecosector::CEcoManager *self, void *object); /* 0x4FAE00 (slot 71, ret 4) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot72(game::ecosector::CEcoManager *self, void *object); /* 0x4FAE20 (slot 72, ret 4) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot28(game::ecosector::CEcoManager *self, void *object, uint32_t id); /* 0x4F8CB0 (slot 28, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot16(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id, uint32_t value); /* 0x4F8910 (slot 16, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot14(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id, uint32_t value); /* 0x4F8840 (slot 14, ret 0xC) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot17(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id); /* 0x4F8970 (slot 17, ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_Slot23(game::ecosector::CEcoManager *self, uint32_t unused, uint32_t id); /* 0x4F8A70 (slot 23, ret 8) */
bool CC_STDCALL S4R_CEcoManager_Slot30(uint32_t unused, uint32_t id, uint32_t *lowWord, uint32_t *highWord); /* 0x4F8E10 (slot 30, ret 0x10) */
uint32_t CC_STDCALL S4R_CEcoManager_Slot81(uint32_t id, uint32_t key); /* 0x4FAEA0 (slot 81, stdcall, ret 8) */
bool CC_THISCALL S4R_CEcoManager_Slot52(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y, uint32_t radius); /* 0x4F9F20 (slot 52, ret 0x14) */
bool CC_THISCALL S4R_CEcoManager_Slot51(game::ecosector::CEcoManager *self, const void *object, int32_t value, uint32_t x, uint32_t y, int32_t radius); /* 0x4F9DB0 (slot 51, ret 0x14) */
bool CC_THISCALL S4R_CEcoManager_Slot49(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4F9CD0 (slot 49, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot50(game::ecosector::CEcoManager *self, const void *object, uint32_t x, uint32_t y); /* 0x4F9D30 (slot 50, ret 0xC) */
bool CC_THISCALL S4R_CEcoManager_Slot29(game::ecosector::CEcoManager *self, void *object, uint32_t first, uint32_t x, uint32_t y); /* 0x4F8CF0 (slot 29, ret 0x10) */
bool CC_THISCALL S4R_CEcoManager_Slot10(game::ecosector::CEcoManager *self, void *object, uint32_t firstColumn, uint32_t pos1, uint32_t secondColumn, uint32_t pos2); /* 0x4F8640 (slot 10, ret 0x14) */
int32_t CC_THISCALL S4R_CEcoManager_Slot31(game::ecosector::CEcoManager *self, const void *object, uint32_t offset);
int32_t CC_THISCALL S4R_CEcoManager_Slot35(game::ecosector::CEcoManager *self, const void *object, uint32_t offset);
int32_t CC_THISCALL S4R_CEcoManager_Slot32(game::ecosector::CEcoManager *self, const game::ecosector::CEcoEntry *entry);
int32_t CC_THISCALL S4R_CEcoManager_Slot33(game::ecosector::CEcoManager *self, const game::ecosector::CEcoEntry *entry);
int32_t CC_THISCALL S4R_CEcoManager_Slot83(game::ecosector::CEcoManager *self, const void *object);
int32_t CC_THISCALL S4R_CEcoManager_Slot84(game::ecosector::CEcoManager *self, const void *object);
uint32_t CC_THISCALL S4R_CEcoManager_Slot77(game::ecosector::CEcoManager *self);
uint32_t CC_THISCALL S4R_CEcoManager_Slot79(game::ecosector::CEcoManager *self);
uint32_t CC_THISCALL S4R_CEcoManager_Slot80(game::ecosector::CEcoManager *self, int32_t value);
uint32_t CC_THISCALL S4R_CEcoManager_Slot78(game::ecosector::CEcoManager *self, int32_t value);
uint32_t CC_THISCALL S4R_CEcoManager_Slot11(game::ecosector::CEcoManager *self, void *visitor, int32_t arg2, int32_t pos);
uint8_t CC_THISCALL S4R_CEcoManager_Slot13(game::ecosector::CEcoManager *self, uint32_t unusedArg, uint32_t id, uint32_t *x, int32_t *y);
uint32_t CC_THISCALL S4R_CEcoManager_Slot12(game::ecosector::CEcoManager *self, uint32_t unusedArg, int32_t x, int32_t y);
int32_t CC_THISCALL S4R_CEcoManager_Slot73(game::ecosector::CEcoManager *self, uint32_t unused);
int32_t CC_THISCALL S4R_CEcoManager_Slot74(game::ecosector::CEcoManager *self, uint32_t index);
void CC_THISCALL S4R_CEcoManager_Slot75(game::ecosector::CEcoManager *self, uint32_t index, int32_t *first, int32_t *second);
int32_t CC_THISCALL S4R_CEcoManager_Slot62(game::ecosector::CEcoManager *self, void *source, uint32_t player, game::ecosector::CEcoTripleList *out); /* 0x4FA350 (slot 62, ret 0xC) */
int32_t CC_THISCALL S4R_CEcoManager_Slot67(game::ecosector::CEcoManager *self, void *source, uint32_t first, uint32_t second, uint32_t third); /* 0x4FA9A0 (slot 67, ret 0x10) */
int32_t CC_THISCALL S4R_CEcoManager_Slot68(game::ecosector::CEcoManager *self, void *source, uint32_t first, uint32_t second, uint32_t third); /* 0x4FAAB0 (slot 68, ret 0x10) */
int32_t CC_THISCALL S4R_CEcoManager_Slot64(game::ecosector::CEcoManager *self, void *source, util::DwordVector *out); /* 0x4FA650 (slot 64, ret 8) */
void CC_THISCALL S4R_CEcoManager_DtorBody(game::ecosector::CEcoManager *self); /* 0x4F76C0 (the destructor body, ret 0) */
void CC_THISCALL S4R_CEcoManager_DestroyElementArrays(void *fieldsAfterVptr); /* 0x4F75F0 (thiscall, ret 0; ecx = this + 4) */
void CC_THISCALL S4R_CEcoManager_SetVtableOnly(game::ecosector::CEcoManager *self); /* 0x4F75A0 (ret 0) */
int32_t CC_THISCALL S4R_CEcoManager_Slot8(game::ecosector::CEcoManager *self, game::ecosector::CEcoManager *manager, uint32_t mode, uint32_t player, game::ecosector::CEcoRecordList *records); /* 0x4F7CB0 (slot 8, ret 0x10) */
uint32_t CC_THISCALL S4R_CEcoManager_StepSiteSearch(game::ecosector::CEcoManager *self, uint32_t kind, uint32_t *kindDword); /* 0x4FAEF0 (ret 8) */
uint32_t CC_THISCALL S4R_CEcoManager_TableWord81C(game::ecosector::CEcoManager *self, int32_t row, uint32_t column); /* 0x4F7160 (ret 8) */
bool CC_THISCALL S4R_CEcoManager_RecordChainHasOwner(game::ecosector::CEcoManager *self, uint32_t recordId); /* 0x4FBAD0 (thiscall: this is ecx, ret 4) */
int32_t CC_THISCALL S4R_CEcoManager_ObjectKindIsNotThree(game::ecosector::CEcoManager *self); /* 0x4FBB70 (thiscall: this is ecx, ret 0) */
bool CC_THISCALL S4R_CEcoManager_BlockHasFlaggedRecord(game::ecosector::CEcoManager *self, uint32_t x, uint32_t y); /* 0x4FBBE0 (thiscall: this is ecx, ret 8) */
bool CC_THISCALL S4R_CEcoManager_CellSuitsKind(game::ecosector::CEcoManager *self, uint32_t kind, uint32_t xx, uint32_t yy, uint32_t value); /* 0x4FB6A0 (thiscall: this is ecx, ret 0x10) */

#endif
