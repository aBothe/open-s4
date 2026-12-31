/* game/ecosector/EcoBuildingTable.hpp - EcoBuildingTable (no RTTI, the name is a guess): the 0x1038-byte object without a vptr
   that 0x4F70D0 creates once and that the economy manager reads. It is a digest of the building table
   (buildings::BuildingFootprint, index column + 83 * race; the column is the building type): the extent of the footprint, the
   number of cells of the site mask and the three building costs. Column 0 of each row is not written.
   Namespace game::ecosector. */
#ifndef S4R_GAME_ECOSECTOR_ECOBUILDINGTABLE_HPP
#define S4R_GAME_ECOSECTOR_ECOBUILDINGTABLE_HPP

#include <stdint.h>
#include <stddef.h>

namespace game::ecosector {

class EcoBuildingTable {
public:
    static constexpr uint32_t kRows = 5;       /* races */
    static constexpr uint32_t kColumns = 83;   /* building types */

    /* the five bytes of an entry: minDx to maxReach of the footprint */
    struct Entry {
        int8_t  minDx;
        int8_t  maxDx;
        int8_t  minDy;
        int8_t  maxDy;
        uint8_t maxReach;
    };
    static_assert(sizeof(Entry) == 5, "EcoBuildingTable::Entry size");

    /* the singleton pointer at 0x7D27FC */
    static EcoBuildingTable *&SingletonSlot() { static EcoBuildingTable *singleton{}; return singleton; }
    /* 0x4F70D0 (cdecl, no arguments; ret 0): the singleton, created when the pointer is null (operator new of 0x1038 bytes, then
       Construct, which stores the singleton itself); returns the pointer at 0x7D27FC. The SEH frame that guards the constructor is
       not reproduced: it only frees the block when the constructor throws. */
    static EcoBuildingTable *Singleton();
    /* 0x4F70C0 (cdecl, no arguments; ret 0): clears the singleton pointer; the object is not freed here */
    static void ClearSingleton();
    /* 0x4F70A0 (thiscall, no arguments; ret 0; returns this in eax): stores this in the singleton slot, then runs InitEntryTable,
       InitWordCounts and InitByteTableB5A */
    EcoBuildingTable *Construct();
    /* 0x4F7220 (thiscall, no arguments; ret 0): the entries of the rows 0 to 4 and the columns 1 to 82 */
    void InitEntryTable();
    /* 0x4F7280 (thiscall, no arguments; ret 0): siteCells gets the number of set bits of the dwords of the site mask */
    void InitWordCounts();
    /* 0x4F7330 (thiscall, no arguments; ret 0): the boards, stone and gold cost of each building */
    void InitByteTableB5A();

    /* 0x4F7130 (thiscall, two stack arguments: row, column; ret 8): the entry at column + 83 * row; a row of 5 or more (signed
       compare) gives null. The column is not checked, as the original. */
    Entry *TableEntry(uint32_t row, uint32_t column);
    /* 0x4F7160 (thiscall; ret 8): siteCells; a row of 5 or more gives 0 */
    uint32_t TableWord81C(int32_t row, uint32_t column) const;
    /* 0x4F7190 (thiscall; ret 8): boardsCost; a row of 5 or more gives 0 */
    uint32_t TableByteB5A(int32_t row, uint32_t column) const;
    /* 0x4F71C0 (thiscall; ret 8): stoneCost; a row of 5 or more gives 0 */
    uint32_t TableByteCF9(int32_t row, uint32_t column) const;
    /* 0x4F71F0 (thiscall; ret 8): goldCost; a row of 5 or more gives 0 */
    uint32_t TableByteE98(int32_t row, uint32_t column) const;

private:
    Entry    entries_[kRows * kColumns];    /* +0x0000 */
    [[maybe_unused]] uint8_t pad081B;
    uint16_t siteCells_[kRows * kColumns];  /* +0x081C */
    uint8_t  boardsCost_[kRows * kColumns]; /* +0x0B5A */
    uint8_t  stoneCost_[kRows * kColumns];  /* +0x0CF9 */
    uint8_t  goldCost_[kRows * kColumns];   /* +0x0E98 */
    [[maybe_unused]] uint8_t pad1037;

    static void CheckLayout()
    {
        static_assert(offsetof(EcoBuildingTable, siteCells_) == 0x81C, "EcoBuildingTable::siteCells_");
        static_assert(offsetof(EcoBuildingTable, boardsCost_) == 0xB5A, "EcoBuildingTable::boardsCost_");
        static_assert(offsetof(EcoBuildingTable, stoneCost_) == 0xCF9, "EcoBuildingTable::stoneCost_");
        static_assert(offsetof(EcoBuildingTable, goldCost_) == 0xE98, "EcoBuildingTable::goldCost_");
        static_assert(sizeof(EcoBuildingTable) == 0x1038, "EcoBuildingTable size");
    }
};

} /* namespace game::ecosector */

#endif
