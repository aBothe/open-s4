/*
 * CellProperty.cpp - the cell property getters of the table at 0x665500 (see CellProperty.hpp). Each getter reads the map
 * globals through Landscape and TileRecord. No EH frame in any of them.
 */
#include "msvc6.h"
#include "game/map/CellProperty.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"

namespace game::map {

namespace {

/* the object table (CObjectList): one pointer per id at 0x738A4C */
void *ObjectOfId(uint32_t id)
{
    return reinterpret_cast<void *const *>(0x00738A4Cu)[id];
}

/* byte 0x24 of an IAnimatedEntity: the frame byte the two entity getters return (guess: the name is the table text) */
const uint32_t kAnimatedFrameOffset = 0x24;
/* byte 0x45 of an object: the byte the Distance getter reads (guess) */
const uint32_t kDistanceOffset = 0x45;
/* the value added by the Distance getter (10000) and by the entity frame getter (100) */
const uint32_t kDistanceBias = 0x2710;
const uint32_t kEntityFrameBias = 0x64;

/* __RTDynamicCast (0x5B03B0, cdecl, five arguments): the object as an IAnimatedEntity (descriptor 0x626AF0) from IEntity
   (descriptor 0x626AD8); null when it is not one */
void *AsAnimatedEntity(void *object)
{
    return ((void *(CC_CDECL *)(void *, int32_t, const void *, const void *, int32_t))0x005B03B0)(
        object, 0, reinterpret_cast<const void *>(0x00626AD8), reinterpret_cast<const void *>(0x00626AF0), 0);
}

/* the cell index y * Size() + x, in 32-bit unsigned arithmetic like the original's imul and add */
uint32_t CellOf(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(y) * static_cast<uint32_t>(Landscape::Get().Size()) + static_cast<uint32_t>(x);
}

/* bit `shift` of the cell's flag byte (0 or 1) */
uint32_t CellFlagBit(int32_t x, int32_t y, uint32_t shift)
{
    const uint8_t flags = Landscape::Get().CellFlags()[CellOf(x, y)];
    return (static_cast<uint32_t>(flags) >> shift) & 1u;
}

} /* namespace */

/* 0x580C70 (stdcall; ret 8): (flags >> 6) & 1 */
uint32_t CellProperty::FlagDecoObject(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 6);
}

/* 0x580CA0 (stdcall; ret 8): (flags >> 4) & 1 */
uint32_t CellProperty::FlagDig(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 4);
}

/* 0x580CD0 (stdcall; ret 8): (flags >> 5) & 1 */
uint32_t CellProperty::FlagWork(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 5);
}

/* 0x580D00 (stdcall; ret 8): (flags >> 1) & 1 */
uint32_t CellProperty::FlagRepelling(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 1);
}

/* 0x580D30 (stdcall; ret 8): flags >> 7 (the byte's bit 7, 0 or 1) */
uint32_t CellProperty::FlagTower(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 7);
}

/* 0x580D60 (stdcall; ret 8): the kind byte (+1) of the cell record, zero-extended */
uint32_t CellProperty::GroundType(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(static_cast<uint8_t>(Landscape::Get().Cells()[CellOf(x, y)].kind));
}

/* 0x580D90 (stdcall; ret 8): the height byte (+0) of the cell record, zero-extended */
uint32_t CellProperty::Height(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(Landscape::Get().Cells()[CellOf(x, y)].height);
}

/* 0x580DD0 (stdcall; ret 8): the step byte of the cell shifted right by 3 (the byte is not masked) */
uint32_t CellProperty::MoveCount(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(Landscape::Get().StepFlags()[CellOf(x, y)]) >> 3;
}

/* 0x580E00 (stdcall; ret 8): the cell is blocked (bit 0 of the flags) or has no object word: 0. Else the byte 0x45 of the object
   of the word, plus 10000 */
uint32_t CellProperty::Distance(int32_t x, int32_t y)
{
    const uint32_t cell = CellOf(x, y);
    if ((Landscape::Get().CellFlags()[cell] & 1u) != 0) {
        return 0;
    }
    const uint32_t id = Landscape::Get().CellWords()[cell];
    if (id == 0) {
        return 0;
    }
    const uint8_t *object = reinterpret_cast<const uint8_t *>(ObjectOfId(id));
    return static_cast<uint32_t>(object[kDistanceOffset]) + kDistanceBias;
}

/* 0x580E50 (stdcall; ret 8): the territory word of the cell (table at 0x9A4124), zero-extended */
uint32_t CellProperty::NormalTileId(int32_t x, int32_t y)
{
    return Landscape::Get().TerritoryIndex()[CellOf(x, y)];
}

/* 0x580E80 (stdcall; ret 8): the territory word w of the cell; the record w's position dword (+8) must equal the packed
   position (y << 16) + x, else 0 */
uint32_t CellProperty::NormalTileCenter(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().TerritoryIndex()[CellOf(x, y)];
    const uint32_t packed = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
    const uint32_t position = static_cast<uint32_t>(static_cast<int>(TileRecord::At(id).Position()));
    return position == packed ? id : 0;
}

/* 0x580EC0 (stdcall; ret 8): the owning player of the cell's tile record (the low nibble of its flags) */
uint32_t CellProperty::OwnerId(int32_t x, int32_t y)
{
    return Landscape::Get().OwnerSlot(CellOf(x, y));
}

/* 0x580EF0 (stdcall; ret 8): the owner-bits byte of the block (x >> 4, y >> 4): index (y >> 4) * 64 + (x >> 4), two bytes per
   block in the table at 0x832828 */
uint32_t CellProperty::OwnerBits1(int32_t x, int32_t y)
{
    const uint32_t block = ((static_cast<uint32_t>(y >> 4)) << 6) + static_cast<uint32_t>(x >> 4);
    return reinterpret_cast<const uint8_t *>(CTiling::kBlockOwnerBits)[block * 2u];
}

/* 0x580F20 (stdcall; ret 8): the word of the cell (table 0x681E08); when it is nonzero and the object is an IAnimatedEntity,
   its byte 0x24 plus 100 */
uint32_t CellProperty::EntityFrame(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().CellWords()[CellOf(x, y)];
    if (id == 0) {
        return 0;
    }
    void *entity = AsAnimatedEntity(ObjectOfId(id));
    if (entity == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(entity)[kAnimatedFrameOffset]) + kEntityFrameBias;
}

/* 0x580F80 (stdcall; ret 8): the object word of the cell (the object store at 0x6829A4); when it is nonzero and the object is
   an IAnimatedEntity, its byte 0x24 */
uint32_t CellProperty::DecoObjectFrame(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().ObjectStore()[CellOf(x, y)];
    if (id == 0) {
        return 0;
    }
    void *entity = AsAnimatedEntity(ObjectOfId(id));
    if (entity == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(entity)[kAnimatedFrameOffset]);
}

/* 0x580FE0 (stdcall; ret 8): the sector of the cell's tile record (the low word of the dword at +4), zero-extended */
uint32_t CellProperty::SectorId(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().TileIds()[CellOf(x, y)];
    return TileRecord::At(id).Sector();
}

/* 0x581010 (stdcall; ret 8): the cell word of the cell (table 0x681E08), zero-extended */
uint32_t CellProperty::MapObjectId(int32_t x, int32_t y)
{
    return Landscape::Get().CellWords()[CellOf(x, y)];
}

/* 0x581040 (stdcall; ret 8): 0 when x or y is odd; else the sector table value (CTiling slot 9, ClampedTable849D34) of the
   cell's territory word. The C++ member is called directly: the original reaches it through the vtable slot. */
int32_t CellProperty::SectorSize(int32_t x, int32_t y)
{
    if (((static_cast<uint32_t>(x) | static_cast<uint32_t>(y)) & 1u) != 0) {
        return 0;
    }
    const uint32_t id = Landscape::Get().TerritoryIndex()[CellOf(x, y)];
    return CTiling::Current()->ClampedTable849D34(static_cast<int32_t>(id));
}

} /* namespace game::map */

/* hook entries: each one returns the value the original leaves in eax */
uint32_t CC_STDCALL S4R_CellProperty_FlagDecoObject(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagDecoObject(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagDig(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagDig(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagWork(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagWork(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagRepelling(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagRepelling(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagTower(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagTower(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_GroundType(int32_t x, int32_t y)
{
    return game::map::CellProperty::GroundType(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_Height(int32_t x, int32_t y)
{
    return game::map::CellProperty::Height(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_MoveCount(int32_t x, int32_t y)
{
    return game::map::CellProperty::MoveCount(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_Distance(int32_t x, int32_t y)
{
    return game::map::CellProperty::Distance(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_NormalTileId(int32_t x, int32_t y)
{
    return game::map::CellProperty::NormalTileId(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_NormalTileCenter(int32_t x, int32_t y)
{
    return game::map::CellProperty::NormalTileCenter(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_OwnerId(int32_t x, int32_t y)
{
    return game::map::CellProperty::OwnerId(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_OwnerBits1(int32_t x, int32_t y)
{
    return game::map::CellProperty::OwnerBits1(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_EntityFrame(int32_t x, int32_t y)
{
    return game::map::CellProperty::EntityFrame(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_DecoObjectFrame(int32_t x, int32_t y)
{
    return game::map::CellProperty::DecoObjectFrame(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_SectorId(int32_t x, int32_t y)
{
    return game::map::CellProperty::SectorId(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_MapObjectId(int32_t x, int32_t y)
{
    return game::map::CellProperty::MapObjectId(x, y);
}

int32_t CC_STDCALL S4R_CellProperty_SectorSize(int32_t x, int32_t y)
{
    return game::map::CellProperty::SectorSize(x, y);
}
