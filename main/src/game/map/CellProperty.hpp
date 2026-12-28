/* game/map/CellProperty.hpp - the cell property getters of the original's property table at 0x665500 (16-byte rows: tag
   byte, getter, name text, cycle length). The table's names are the trace names of the getters (for example "Flag: Tower", "Height",
   "Sector Size"); the lookup at 0x581310 walks the rows and calls the getter of the matching tag. Every getter is stdcall with
   two arguments (x first, then y; the cell is y * Size() + x) and returns eax. The class names are guesses from the table text.
   Namespace game::map. */
#ifndef S4R_GAME_MAP_CELLPROPERTY_HPP
#define S4R_GAME_MAP_CELLPROPERTY_HPP

#include "msvc6.h"

namespace game::map {

class CellProperty {
public:
    /* 0x00A325A4: the game mode the cell getters read; the row lookup (LookupRowByTag) also uses it as its row counter */
    static int32_t &InGameMode() { return GAME_VAR(int32_t, EXE_ADDRESS(0x00A325A4)); }
    /* 0x006654F8: the table index of the row the last lookup found (-1 after a lookup that found none) */
    static int32_t &LastRowIndex() { return GAME_VAR(int32_t, EXE_ADDRESS(0x006654F8)); }
    /* 0x580C70 (stdcall; ret 8; table tag 0x4B "Flag: Deco Object"): bit 6 of the cell flags */
    static uint32_t FlagDecoObject(int32_t x, int32_t y);
    /* 0x580CA0 (stdcall; ret 8; tag 0x68 "Flag: Dig"): bit 4 of the cell flags */
    static uint32_t FlagDig(int32_t x, int32_t y);
    /* 0x580CD0 (stdcall; ret 8; tag 0x6A "Flag: Work"): bit 5 of the cell flags */
    static uint32_t FlagWork(int32_t x, int32_t y);
    /* 0x580D00 (stdcall; ret 8; tag 0x6B "Flag: Repelling"): bit 1 of the cell flags */
    static uint32_t FlagRepelling(int32_t x, int32_t y);
    /* 0x580D30 (stdcall; ret 8; tag 0x46 "Flag: Tower"): bit 7 of the cell flags */
    static uint32_t FlagTower(int32_t x, int32_t y);
    /* 0x580D60 (stdcall; ret 8; tag 0x47 "Ground Type"): the kind byte (+1) of the cell record */
    static uint32_t GroundType(int32_t x, int32_t y);
    /* 0x580D90 (stdcall; ret 8; tag 0x48 "Height"): the height byte (+0) of the cell record */
    static uint32_t Height(int32_t x, int32_t y);
    /* 0x580DD0 (stdcall; ret 8; tag 0x6D "Move Count"): the step byte of the cell shifted right by 3 (no mask) */
    static uint32_t MoveCount(int32_t x, int32_t y);
    /* 0x580E00 (stdcall; ret 8; tag 0x44 "Distance"; name is the table text, meaning a guess): 0 when bit 0 of the cell flags is
       set or the cell's word is 0; else byte 0x45 of the object of that word, plus 10000 */
    static uint32_t Distance(int32_t x, int32_t y);
    /* 0x580E50 (stdcall; ret 8; tag 0x6E "Normal-Tile Id"): the territory word of the cell (table at 0x9A4124) */
    static uint32_t NormalTileId(int32_t x, int32_t y);
    /* 0x580E80 (stdcall; ret 8; tag 0x4E "Normal-Tile Center"): the territory word of the cell when its record's position is
       (x, y) (the packed position (y << 16) + x), else 0 */
    static uint32_t NormalTileCenter(int32_t x, int32_t y);
    /* 0x580EC0 (stdcall; ret 8; tag 0x6F "Owner Id"): the owning player of the cell's tile record (low nibble) */
    static uint32_t OwnerId(int32_t x, int32_t y);
    /* 0x402F70 (fastcall, the cell index in ecx; plain ret): the owning player of the tile record of the cell (low nibble); the
       index form of OwnerId. Implementation: game/map/CellProperty_OwningPlayer_Sweep12.cpp */
    static uint32_t OwningPlayerOfCell(uint32_t cell);
    /* 0x580EF0 (stdcall; ret 8; tag 0x4F "Owner Bits 1"): the owner-bits byte of the 16 x 16 block that holds the cell (signed
       coordinates shifted right by 4; table 0x832828, two bytes per block, 0x80 per row of blocks) */
    static uint32_t OwnerBits1(int32_t x, int32_t y);
    /* 0x580F20 (stdcall; ret 8; tag 0x41 "Entity Frame"): when the cell's word is nonzero and its object is an IAnimatedEntity,
       byte 0x24 of it plus 100; else 0 */
    static uint32_t EntityFrame(int32_t x, int32_t y);
    /* 0x580F80 (stdcall; ret 8; tag 0x4A "Deco Object Frame"): the object word of the cell (the object store); when nonzero and
       the object is an IAnimatedEntity, byte 0x24 of it; else 0 */
    static uint32_t DecoObjectFrame(int32_t x, int32_t y);
    /* 0x580FE0 (stdcall; ret 8; tag 0x54 "Sector Id"): the sector of the cell's tile record (low word) */
    static uint32_t SectorId(int32_t x, int32_t y);
    /* 0x581010 (stdcall; ret 8; tag 0x74 "Map-Object Id"): the cell word of the cell (table 0x681E08) */
    static uint32_t MapObjectId(int32_t x, int32_t y);
    /* 0x581040 (stdcall; ret 8; tag 0x5A "Sector Size"): 0 when x or y is odd; else the value of the sector table (CTiling
       slot 9) for the cell's territory word */
    static int32_t SectorSize(int32_t x, int32_t y);
    /* 0x580B50 (stdcall; ret 8; tag 0x56 "Fogging"): the mode global at 0xA325A4 (its name is not known) selects: 0..3 give the
       CFogging value of the cell index from vtable slots 16..19 (CellLevelsPrimary, CellLevelsSecondary, GridPrimary,
       GridSecondary); any other value gives 1 when the cell is visible for the local player (IsCellVisible), else 0 */
    static uint32_t Fogging(int32_t x, int32_t y);
    /* 0x580BE0 (stdcall; ret 8; tag 0x4C "Logic Update"): dword +0x30 of the object of the cell word when its kind byte (+0x0A)
       is 1; else 0 */
    static uint32_t LogicUpdate(int32_t x, int32_t y);
    /* 0x580C20 (stdcall; ret 8; tag 0x66 "Flag: Blocked Land"): bit 0 of the cell flags */
    static uint32_t FlagBlockedLand(int32_t x, int32_t y);
    /* 0x580C40 (stdcall; ret 8; tag 0x67 "Flag: Building"): bit 3 of the cell flags */
    static uint32_t FlagBuilding(int32_t x, int32_t y);
    /* 0x580DB0 (stdcall; ret 8; tag 0x4D "Move Costs"): the low three bits of the step byte */
    static uint32_t MoveCosts(int32_t x, int32_t y);
    /* 0x581090 (stdcall; ret 8; tag 0x72 "Resource Amount"): the low nibble of the level byte (LevelBytes) */
    static uint32_t ResourceAmount(int32_t x, int32_t y);
    /* 0x5810B0 (stdcall; ret 8; tag 0x52 "Resource Type"): the high nibble of the level byte when its low nibble is nonzero; else 0 */
    static uint32_t ResourceType(int32_t x, int32_t y);
    /* 0x5810E0 (stdcall; ret 8; tag 0x75 "War Map: Number of entities"): 0 when x or y is odd; else the word at 0x9A4692 + 4 * index,
       index = block * 5 + (value at 0xA325A4 % 5), block = (y >> 4) * 64 + (x >> 4) */
    static uint32_t WarMapEntityWord(int32_t x, int32_t y);
    /* 0x581130 (stdcall; ret 8; tag 0x55 "Water Count"): 0 when x or y is odd; else twice the byte of the block (table 0x86ADBC,
       block index as in WarMapEntityWord) */
    static uint32_t WaterCount(int32_t x, int32_t y);
    /* 0x581160 (stdcall; ret 8; tag 0x77 "Walking State"): 0 when the cell's flag bit 0 is set, its cell word is 0, or the object's
       +0x54 pointer is null; else vtable slot 13 of that pointer's object, called with one argument 0 */
    static uint32_t WalkingState(int32_t x, int32_t y);
    /* 0x5811B0 (stdcall; ret 8; tag 0x57 "Water Flags"): the ship word of the cell minus 0xC000 when it is at least 0xC000; else 0 */
    static uint32_t WaterFlags(int32_t x, int32_t y);
    /* 0x581210 (stdcall; ret 8; tag 0x58 "X / Y"; name is the table text, meaning a guess): returns 0 when both x and y are
       multiples of 8; else x when x is a multiple of 8 and y is even; else y when y is a multiple of 8 and x is even; else 0 */
    static uint32_t XOrY(int32_t x, int32_t y);
    /* 0x581AF0 (cdecl, two arguments: the name and the tag value; ret 0): false when the tag is neither 0 nor an ASCII letter, or
       when the table's first getter is null. Else the first row (its getter must not be null) whose name equals the name
       case-insensitively (_strnicmp, 256 characters) takes the tag byte: true. */
    static bool SetRowTagByName(const char *name, int32_t tag);
    /* 0x581310 (cdecl, one argument: the tag byte; ret 0; returns eax): the getter of the row with that tag, else 0; see the .cpp */
    static uint32_t LookupRowByTag(uint8_t tag);
    /* 0x580840 (stdcall; ret 8; name is a guess): the cell record of the block that holds (x, y) (records of 42 bytes at 0x7DB3A8,
       index BlockOf); the byte at +0x1F + the mode global when the mode is above zero, else the byte at +0x27 */
    static uint32_t RecordByteForMode(int32_t x, int32_t y);
    /* 0x580890 (stdcall; ret 8; name is a guess): the 16-bit word at +2 * the mode global in the cell record of the block that holds
       (x, y) (records of 42 bytes at 0x7DB3A8) */
    static uint32_t RecordWordForMode(int32_t x, int32_t y);
    /* 0x5808D0 (stdcall; ret 8; tag 0x62 "Building Id"): KindEightIdOrZero of the cell word; 0 when the word is 0 */
    static uint32_t BuildingId(int32_t x, int32_t y);
    /* 0x580910 (stdcall; ret 8; tag 0x43 "Catapult-Sector Id"): the sector (+4) of the tile record whose index is CatapultTileId */
    static uint32_t CatapultSectorId(int32_t x, int32_t y);
    /* 0x580950 (stdcall; ret 8; tag 0x63 "Catapult-Tile Id"): the word of the cell in the table at 0x9A4128 when it is below 0x8000;
       else 0 */
    static uint32_t CatapultTileId(int32_t x, int32_t y);
    /* 0x580990 (stdcall; ret 8; tag 0x64 "Deco-Object Id"): the object-store word of the cell (ObjectStore), zero-extended */
    static uint32_t DecoObjectId(int32_t x, int32_t y);
    /* 0x5809C0 (stdcall; ret 8; tag 0x45 "Eco-Sector Id"): the eco sector (+6) of the tile record whose index is the territory word
       of the cell */
    static uint32_t EcoSectorId(int32_t x, int32_t y);
    /* 0x5809F0 (stdcall; ret 8; tag 0x42 "Square Borders"; name is the table text): x >> 4 when x is a multiple of 16; else y >> 4
       when y is a multiple of 16; else 0 */
    static int32_t SquareBorders(int32_t x, int32_t y);
    /* 0x580A30 (stdcall; ret 8; tag 0x61 "Entity Dir"): 0 when the cell's flag bit 0 is set or its cell word is 0; else the signed byte
       +0x44 of the object of that word, plus 10 */
    static int32_t EntityDir(int32_t x, int32_t y);
    /* 0x580A80 (stdcall; ret 8; tag 0x65 "Entity Task"): when the cell word's object has kind 1 (byte +0x0A), the signed byte +4 of the
       block at +0x64 of that object; else 0 */
    static int32_t EntityTask(int32_t x, int32_t y);
    /* 0x580B20 (stdcall; ret 8; tag unknown, not in the table rows above): bit 2 of the cell flags (guess: a flag name) */
    static uint32_t FlagBit2(int32_t x, int32_t y);
    /* 0x580AC0 (stdcall; ret 8; tag unknown): 0 when the cell word is 0 or the object is not a cast to the class at 0x62C198
       (cast from IEntity, descriptor 0x626AD8); else byte +0x67 of that object (guess: the class is not known) */
    static uint32_t CastByte67(int32_t x, int32_t y);
};

} /* namespace game::map */

/* hook entries (stdcall, two arguments, ret 8; the rebuilt code is in CellProperty.cpp) */
uint32_t CC_STDCALL S4R_CellProperty_FlagDecoObject(int32_t x, int32_t y);      /* 0x580C70 */
uint32_t CC_STDCALL S4R_CellProperty_FlagDig(int32_t x, int32_t y);             /* 0x580CA0 */
uint32_t CC_STDCALL S4R_CellProperty_FlagWork(int32_t x, int32_t y);            /* 0x580CD0 */
uint32_t CC_STDCALL S4R_CellProperty_FlagRepelling(int32_t x, int32_t y);       /* 0x580D00 */
uint32_t CC_STDCALL S4R_CellProperty_FlagTower(int32_t x, int32_t y);           /* 0x580D30 */
uint32_t CC_STDCALL S4R_CellProperty_GroundType(int32_t x, int32_t y);          /* 0x580D60 */
uint32_t CC_STDCALL S4R_CellProperty_Height(int32_t x, int32_t y);              /* 0x580D90 */
uint32_t CC_STDCALL S4R_CellProperty_MoveCount(int32_t x, int32_t y);           /* 0x580DD0 */
uint32_t CC_STDCALL S4R_CellProperty_Distance(int32_t x, int32_t y);            /* 0x580E00 */
uint32_t CC_STDCALL S4R_CellProperty_NormalTileId(int32_t x, int32_t y);       /* 0x580E50 */
uint32_t CC_STDCALL S4R_CellProperty_NormalTileCenter(int32_t x, int32_t y);   /* 0x580E80 */
uint32_t CC_STDCALL S4R_CellProperty_OwnerId(int32_t x, int32_t y);            /* 0x580EC0 */
uint32_t CC_STDCALL S4R_CellProperty_OwnerBits1(int32_t x, int32_t y);         /* 0x580EF0 */
uint32_t CC_STDCALL S4R_CellProperty_EntityFrame(int32_t x, int32_t y);        /* 0x580F20 */
uint32_t CC_STDCALL S4R_CellProperty_DecoObjectFrame(int32_t x, int32_t y);    /* 0x580F80 */
uint32_t CC_STDCALL S4R_CellProperty_SectorId(int32_t x, int32_t y);           /* 0x580FE0 */
uint32_t CC_STDCALL S4R_CellProperty_MapObjectId(int32_t x, int32_t y);        /* 0x581010 */
int32_t CC_STDCALL S4R_CellProperty_SectorSize(int32_t x, int32_t y);          /* 0x581040 */
uint32_t CC_STDCALL S4R_CellProperty_Fogging(int32_t x, int32_t y);            /* 0x580B50 */
uint32_t CC_STDCALL S4R_CellProperty_LogicUpdate(int32_t x, int32_t y);        /* 0x580BE0 */
uint32_t CC_STDCALL S4R_CellProperty_FlagBlockedLand(int32_t x, int32_t y);    /* 0x580C20 */
uint32_t CC_STDCALL S4R_CellProperty_FlagBuilding(int32_t x, int32_t y);       /* 0x580C40 */
uint32_t CC_STDCALL S4R_CellProperty_MoveCosts(int32_t x, int32_t y);          /* 0x580DB0 */
uint32_t CC_STDCALL S4R_CellProperty_ResourceAmount(int32_t x, int32_t y);     /* 0x581090 */
uint32_t CC_STDCALL S4R_CellProperty_ResourceType(int32_t x, int32_t y);       /* 0x5810B0 */
uint32_t CC_STDCALL S4R_CellProperty_WarMapEntityWord(int32_t x, int32_t y);   /* 0x5810E0 */
uint32_t CC_STDCALL S4R_CellProperty_WaterCount(int32_t x, int32_t y);         /* 0x581130 */
uint32_t CC_STDCALL S4R_CellProperty_WalkingState(int32_t x, int32_t y);       /* 0x581160 */
uint32_t CC_STDCALL S4R_CellProperty_WaterFlags(int32_t x, int32_t y);         /* 0x5811B0 */
uint32_t CC_STDCALL S4R_CellProperty_XOrY(int32_t x, int32_t y);               /* 0x581210 */
uint32_t CC_STDCALL S4R_CellProperty_RecordByteForMode(int32_t x, int32_t y);  /* 0x580840 */
uint32_t CC_STDCALL S4R_CellProperty_RecordWordForMode(int32_t x, int32_t y);  /* 0x580890 */
uint32_t CC_STDCALL S4R_CellProperty_BuildingId(int32_t x, int32_t y);         /* 0x5808D0 */
uint32_t CC_STDCALL S4R_CellProperty_CatapultSectorId(int32_t x, int32_t y);   /* 0x580910 */
uint32_t CC_STDCALL S4R_CellProperty_CatapultTileId(int32_t x, int32_t y);     /* 0x580950 */
uint32_t CC_STDCALL S4R_CellProperty_DecoObjectId(int32_t x, int32_t y);       /* 0x580990 */
uint32_t CC_STDCALL S4R_CellProperty_EcoSectorId(int32_t x, int32_t y);        /* 0x5809C0 */
int32_t CC_STDCALL S4R_CellProperty_SquareBorders(int32_t x, int32_t y);       /* 0x5809F0 */
int32_t CC_STDCALL S4R_CellProperty_EntityDir(int32_t x, int32_t y);           /* 0x580A30 */
int32_t CC_STDCALL S4R_CellProperty_EntityTask(int32_t x, int32_t y);          /* 0x580A80 */
bool CC_CDECL S4R_CellProperty_SetRowTagByName(const char *name, int32_t tag); /* 0x581AF0 (cdecl; ret 0) */
uint32_t CC_CDECL S4R_CellProperty_LookupRowByTag(uint8_t tag);                 /* 0x581310 (cdecl; ret 0) */
uint32_t CC_STDCALL S4R_CellProperty_FlagBit2(int32_t x, int32_t y);           /* 0x580B20 */
uint32_t CC_STDCALL S4R_CellProperty_CastByte67(int32_t x, int32_t y);         /* 0x580AC0 */
uint32_t CC_FASTCALL S4R_CellProperty_OwningPlayerOfCell(uint32_t cell);       /* 0x402F70 (fastcall; ret 0) */

#endif
