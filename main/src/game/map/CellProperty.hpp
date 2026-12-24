/* game/map/CellProperty.hpp - the cell property getters of the original's property table at 0x665500 (16-byte rows: tag
   byte, getter, name text, zero). The table's names are the trace names of the getters (for example "Flag: Tower", "Height",
   "Sector Size"); the lookup at 0x581310 walks the rows and calls the getter of the matching tag. Every getter is stdcall with
   two arguments (x first, then y; the cell is y * Size() + x) and returns eax. The class names are guesses from the table text.
   Namespace game::map. */
#ifndef S4R_GAME_MAP_CELLPROPERTY_HPP
#define S4R_GAME_MAP_CELLPROPERTY_HPP

#include "msvc6.h"

namespace game::map {

class CellProperty {
public:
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

#endif
