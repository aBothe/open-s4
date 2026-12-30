/*
 * CellProperty.cpp - the cell property getters of the table at 0x665500 (see CellProperty.hpp). Each getter reads the map
 * globals through Landscape and TileRecord. No EH frame in any of them.
 */
#include "game/objects/CastEntity.hpp"
#include "game/movement/WalkTablesMemory.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/map/CTilingState.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/RttiTypes.hpp"
#include "msvc6.h"
#include "game/map/CellProperty.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/MapSector.hpp"
#include "game/map/TileRecord.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/trace/TraceText.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/ai/darktribe/DarkTribeModeDispatch.hpp"

namespace game::map {

namespace {

/* the object table (CObjectList): one pointer per id at 0x738A4C */
void *ObjectOfId(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

/* byte 0x24 of an IAnimatedEntity: the frame byte the two entity getters return (guess: the name is the table text) */
const uint32_t kAnimatedFrameOffset = 0x24;
/* byte 0x45 of an object: the byte the Distance getter reads (guess) */
const uint32_t kDistanceOffset = 0x45;
/* the value added by the Distance getter (10000) and by the entity frame getter (100) */
const uint32_t kDistanceBias = 0x2710;
const uint32_t kEntityFrameBias = 0x64;
/* the object of Logic Update: the kind byte (+0x0A) that must be 1, and the dword (+0x30) it returns (guesses from the table text) */
const uint32_t kLogicUpdateKindOffset = 0x0A;
const uint8_t kLogicUpdateKind = 1;
const uint32_t kLogicUpdateValueOffset = 0x30;
/* the object of Walking State: the dword at +0x54 (its class is not known) and the vtable slot called on it (0x34 / 4) */
const uint32_t kWalkingStateOffset = 0x54;
const uint32_t kWalkingStateSlot = 13;
/* the object of Entity Dir: the signed byte at +0x44, plus 10 (names from the table text, guesses) */
const uint32_t kEntityDirOffset = 0x44;
const int32_t kEntityDirBias = 10;
/* the object of Entity Task: the pointer at +0x64, and the signed byte +4 of the block it points to (guesses) */
const uint32_t kEntityTaskBlockOffset = 0x64;
const uint32_t kEntityTaskByteOffset = 4;
/* the byte the CastByte67 getter reads from the cast object (name unknown) */
const uint32_t kCastByte67Offset = 0x67;

/* __RTDynamicCast (0x5B03B0, cdecl, five arguments): the object as an IAnimatedEntity (descriptor 0x626AF0) from IEntity
   (descriptor 0x626AD8); null when it is not one */
void *AsAnimatedEntity(void *object)
{
    return game::simulation::CastEntity(object, game::RttiTypes::IAnimatedEntity());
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

/* the block index of the 16 x 16 block that holds (x, y): (y >> 4) * 64 + (x >> 4), in 32-bit unsigned arithmetic */
uint32_t BlockOf(int32_t x, int32_t y)
{
    return (static_cast<uint32_t>(y >> 4) << 6) + static_cast<uint32_t>(x >> 4);
}

/* true when x or y is odd (the original's test of the low bit of x | y) */
bool EitherOdd(int32_t x, int32_t y)
{
    return ((static_cast<uint32_t>(x) | static_cast<uint32_t>(y)) & 1u) != 0;
}

/* the mode global at 0xA325A4 (its name is not known; read as a signed value by the getters that use it) */

/* one row of the property table at 0x665500: the tag byte, the getter (zero ends the table), the name text and the cycle
   length dword (the lookup's counter wraps to 0 at it; 0x581310) */
struct PropertyRow {
    uint8_t     tag;      /* +0x00: the letter that selects the getter */
    uint8_t     pad01[3];
    void       *getter;   /* +0x04 */
    const char *name;     /* +0x08 */
    uint32_t    cycleLength; /* +0x0C */
};
static_assert(sizeof(PropertyRow) == 0x10, "PropertyRow size");
static_assert(offsetof(PropertyRow, getter) == 0x04, "PropertyRow::getter");
static_assert(offsetof(PropertyRow, name) == 0x08, "PropertyRow::name");
static_assert(offsetof(PropertyRow, cycleLength) == 0x0C, "PropertyRow::cycleLength");

/* one row of the second property table at 0x6657D0 (8 bytes): the tag byte and a value dword; a zero value ends the table */
struct SecondaryPropertyRow {
    uint8_t  tag;      /* +0x00 */
    uint8_t  pad01[3];
    const char *value; /* +0x04: a script chunk */
};
static_assert(sizeof(SecondaryPropertyRow) == 0x08, "SecondaryPropertyRow size");
static_assert(offsetof(SecondaryPropertyRow, value) == 0x04, "SecondaryPropertyRow::value");

/* 0x5811F0 and 0x581200 (stdcall; ret 8): the getters of the rows "X" and "Y", the argument itself */
uint32_t CC_STDCALL CellXGetter(int32_t x, int32_t) { return static_cast<uint32_t>(x); }
uint32_t CC_STDCALL CellYGetter(int32_t, int32_t y) { return static_cast<uint32_t>(y); }

/* the property table (0x665500 in the exe); SetRowTagByName writes the tags, so it is not const. The original has no end row: its
   walk runs on into the second table and the texts behind it (an unknown name or tag reads garbage there, and the tag '+' gets the
   address of the script text as a getter). This table ends after 'Z', so '+' reaches the second table. */
PropertyRow propertyTable[] = {
    {'a', {}, reinterpret_cast<void *>(&S4R_CellProperty_EntityDir), "Entity Dir", 0},
    {'A', {}, reinterpret_cast<void *>(&S4R_CellProperty_EntityFrame), "Entity Frame", 0},
    {'b', {}, reinterpret_cast<void *>(&S4R_CellProperty_BuildingId), "Building Id", 0},
    {'B', {}, reinterpret_cast<void *>(&S4R_CellProperty_SquareBorders), "Square Borders", 0},
    {'c', {}, reinterpret_cast<void *>(&S4R_CellProperty_CatapultTileId), "Catapult-Tile Id", 0},
    {'C', {}, reinterpret_cast<void *>(&S4R_CellProperty_CatapultSectorId), "Catapult-Sector Id", 0},
    {'d', {}, reinterpret_cast<void *>(&S4R_CellProperty_DecoObjectId), "Deco-Object Id", 0},
    {'D', {}, reinterpret_cast<void *>(&S4R_CellProperty_Distance), "Distance", 0},
    {'e', {}, reinterpret_cast<void *>(&S4R_CellProperty_EntityTask), "Entity Task", 0},
    {'E', {}, reinterpret_cast<void *>(&S4R_CellProperty_EcoSectorId), "Eco-Sector Id", 0},
    {'f', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagBlockedLand), "Flag: Blocked Land", 0},
    {'F', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagTower), "Flag: Tower", 0},
    {'g', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagBuilding), "Flag: Building", 0},
    {'G', {}, reinterpret_cast<void *>(&S4R_CellProperty_GroundType), "Ground Type", 0},
    {'h', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagDig), "Flag: Dig", 0},
    {'H', {}, reinterpret_cast<void *>(&S4R_CellProperty_Height), "Height", 0},
    {'j', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagWork), "Flag: Work", 0},
    {'J', {}, reinterpret_cast<void *>(&S4R_CellProperty_DecoObjectFrame), "Deco Object Frame", 0},
    {'k', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagRepelling), "Flag: Repelling", 0},
    {'K', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagDecoObject), "Flag: Deco Object", 0},
    {'l', {}, reinterpret_cast<void *>(&S4R_CellProperty_FlagBit2), "DarkLand", 0},
    {'L', {}, reinterpret_cast<void *>(&S4R_CellProperty_LogicUpdate), "Logic Update", 0},
    {'m', {}, reinterpret_cast<void *>(&S4R_CellProperty_MoveCount), "Move Count", 0},
    {'M', {}, reinterpret_cast<void *>(&S4R_CellProperty_MoveCosts), "Move Costs", 0},
    {'n', {}, reinterpret_cast<void *>(&S4R_CellProperty_NormalTileId), "Normal-Tile Id", 0},
    {'N', {}, reinterpret_cast<void *>(&S4R_CellProperty_NormalTileCenter), "Normal-Tile Center", 0},
    {'o', {}, reinterpret_cast<void *>(&S4R_CellProperty_OwnerId), "Owner Id", 0},
    {'O', {}, reinterpret_cast<void *>(&S4R_CellProperty_OwnerBits1), "Owner Bits 1", 0},
    {'p', {}, reinterpret_cast<void *>(&S4R_CellProperty_RecordWordForMode), "Resource map resource info", 8},
    {'P', {}, reinterpret_cast<void *>(&S4R_CellProperty_RecordByteForMode), "Resource map ground info", 8},
    {'r', {}, reinterpret_cast<void *>(&S4R_CellProperty_ResourceAmount), "Resource Amount", 0},
    {'R', {}, reinterpret_cast<void *>(&S4R_CellProperty_ResourceType), "Resource Type", 0},
    {'t', {}, reinterpret_cast<void *>(&S4R_CellProperty_MapObjectId), "Map-Object Id", 0},
    {'T', {}, reinterpret_cast<void *>(&S4R_CellProperty_SectorId), "Sector Id", 0},
    {'u', {}, reinterpret_cast<void *>(&S4R_CellProperty_WarMapEntityWord), "War Map: Number of entities", 5},
    {'U', {}, reinterpret_cast<void *>(&S4R_CellProperty_WaterCount), "Water Count", 0},
    {'v', {}, reinterpret_cast<void *>(&S4R_CellProperty_CastByte67), "Vehicle Task", 0},
    {'V', {}, reinterpret_cast<void *>(&S4R_CellProperty_Fogging), "Fogging", 5},
    {'w', {}, reinterpret_cast<void *>(&S4R_CellProperty_WalkingState), "Walking State", 0},
    {'W', {}, reinterpret_cast<void *>(&S4R_CellProperty_WaterFlags), "Water Flags", 0},
    {'x', {}, reinterpret_cast<void *>(&CellXGetter), "X", 0},
    {'X', {}, reinterpret_cast<void *>(&S4R_CellProperty_XOrY), "X / Y", 0},
    {'y', {}, reinterpret_cast<void *>(&CellYGetter), "Y", 0},
    {'Y', {}, reinterpret_cast<void *>(&S4R_DarkTribeDispatchByMode_581260), "DarkTribe Debug", 6},
    {'Z', {}, reinterpret_cast<void *>(&S4R_CellProperty_SectorSize), "Sector Size", 0},
    {0, {}, nullptr, nullptr, 0},
};
/* the second table (0x6657D0 in the exe) */
SecondaryPropertyRow secondaryPropertyTable[] = {
    {'+', {}, "Magic.IncreaseMana(1, 10)"},
    {0, {}, nullptr},
};

/* the first row of the property table and of the second table */
PropertyRow *PropertyRows() { return propertyTable; }
SecondaryPropertyRow *SecondaryPropertyRows() { return secondaryPropertyTable; }
/* the 4-byte entries of the table at 0x9A4692, indexed by a byte distance of 4 * index (the original's form) */
const uint16_t &WarMapEntityWordAt(uint32_t index) { return *reinterpret_cast<const uint16_t *>(::game::movement::WalkTablesMemory::Instance().FirstCell() + 2 + index * 4u); }

/* _strnicmp of the game's C runtime import (the slot at 0x5C1614, cdecl) */
int StrNiCmp(const char *a, const char *b, size_t count)
{
    return ((int(CC_CDECL *)(const char *, const char *, size_t))IAT_PTR(0x005C1614u))(a, b, count);
}

/* 0x581450 (thiscall on the global string at 0x7B8E90, one argument: the text; ret 4): the original's string store, called */
void LogLine(const char *text)
{
    game::trace::S4R_TraceText_Assign_581450(&game::trace::TraceText::Current(), text); /* 0x581450 */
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
    return ::game::map::CTilingState::Instance().BlockOwnerBytes()[block * 2u];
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

/* 0x580B50 (stdcall; ret 8): the mode global 0 to 3 selects CFogging vtable slot 16 + mode (CellLevelsPrimary, CellLevelsSecondary,
   GridPrimary, GridSecondary), called with the cell index; other modes give IsCellVisible (vtable slot 8) as 0 or 1 */
uint32_t CellProperty::Fogging(int32_t x, int32_t y)
{
    const uint32_t index = CellOf(x, y);
    CFogging *fogging = CFogging::Current();
    const uint32_t mode = static_cast<uint32_t>(::game::map::CellProperty::InGameMode());
    switch (mode) {
    case 0:
        return fogging->CellLevelsPrimary(static_cast<int32_t>(index));
    case 1:
        return fogging->CellLevelsSecondary(static_cast<int32_t>(index));
    case 2:
        return fogging->GridPrimary(static_cast<int32_t>(index));
    case 3:
        return fogging->GridSecondary(static_cast<int32_t>(index));
    default:
        return fogging->IsCellVisible(x, y) ? 1u : 0u;
    }
}

/* 0x580BE0 (stdcall; ret 8): the object of the cell word (the word is not tested: table entry 0 is read too); when the object is
   not null and its kind byte (+0x0A) is 1, the dword at +0x30; else 0 */
uint32_t CellProperty::LogicUpdate(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().CellWords()[CellOf(x, y)];
    const uint8_t *object = reinterpret_cast<const uint8_t *>(ObjectOfId(id));
    if (object == nullptr || object[kLogicUpdateKindOffset] != kLogicUpdateKind) {
        return 0;
    }
    return *reinterpret_cast<const uint32_t *>(object + kLogicUpdateValueOffset);
}

/* 0x580C20 (stdcall; ret 8): bit 0 of the cell flags */
uint32_t CellProperty::FlagBlockedLand(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 0);
}

/* 0x580C40 (stdcall; ret 8): bit 3 of the cell flags */
uint32_t CellProperty::FlagBuilding(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 3);
}

/* 0x580DB0 (stdcall; ret 8): the low three bits of the step byte */
uint32_t CellProperty::MoveCosts(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(Landscape::Get().StepFlags()[CellOf(x, y)]) & 7u;
}

/* 0x581090 (stdcall; ret 8): the low nibble of the level byte of the cell */
uint32_t CellProperty::ResourceAmount(int32_t x, int32_t y)
{
    return static_cast<uint32_t>(Landscape::Get().LevelBytes()[CellOf(x, y)]) & 0xFu;
}

/* 0x5810B0 (stdcall; ret 8): the high nibble of the level byte when its low nibble is nonzero; else 0 */
uint32_t CellProperty::ResourceType(int32_t x, int32_t y)
{
    const uint32_t level = static_cast<uint32_t>(Landscape::Get().LevelBytes()[CellOf(x, y)]);
    if ((level & 0xFu) == 0) {
        return 0;
    }
    return level >> 4;
}

/* 0x5810E0 (stdcall; ret 8): 0 when x or y is odd; else the word of the 4-byte table at 0x9A4692 at the index block * 5 + (the
   global at 0xA325A4 % 5), the remainder taken as the original's signed idiv does it */
uint32_t CellProperty::WarMapEntityWord(int32_t x, int32_t y)
{
    if (EitherOdd(x, y)) {
        return 0;
    }
    const int32_t remainder = ::game::map::CellProperty::InGameMode() % 5;
    const uint32_t index = BlockOf(x, y) * 5u + static_cast<uint32_t>(remainder);
    return WarMapEntityWordAt(index);
}

/* 0x581130 (stdcall; ret 8): 0 when x or y is odd; else twice the byte of the block in the table at 0x86ADBC */
uint32_t CellProperty::WaterCount(int32_t x, int32_t y)
{
    if (EitherOdd(x, y)) {
        return 0;
    }
    /* 0x86ADBC is the byte array itself (indexed directly by the original), not a pointer variable */
    const uint8_t *blocks = game::animals::CAnimalManager::MapLevel();
    return static_cast<uint32_t>(blocks[BlockOf(x, y)]) * 2u;
}

/* 0x581160 (stdcall; ret 8): 0 when the flag bit 0 of the cell is set, its cell word is 0, or the object's dword at +0x54 is null;
   else the result of vtable slot 13 (0x34) of that object, called with one argument 0 (guess: the object is not named yet) */
uint32_t CellProperty::WalkingState(int32_t x, int32_t y)
{
    const uint32_t cell = CellOf(x, y);
    if ((Landscape::Get().CellFlags()[cell] & 1u) != 0) {
        return 0;
    }
    const uint32_t id = Landscape::Get().CellWords()[cell];
    if (id == 0) {
        return 0;
    }
    void *const object = ObjectOfId(id);
    void *const sub = *reinterpret_cast<void *const *>(static_cast<const uint8_t *>(object) + kWalkingStateOffset);
    if (sub == nullptr) {
        return 0;
    }
    using Slot13 = uint32_t(CC_THISCALL *)(void *, uint32_t);
    void *const *vtable = *reinterpret_cast<void *const *const *>(sub);
    return reinterpret_cast<Slot13>(vtable[kWalkingStateSlot])(sub, 0u);
}

/* 0x5811B0 (stdcall; ret 8): the ship word of the cell (table 0xA094C8) minus 0xC000 when it is at least 0xC000; else 0 */
uint32_t CellProperty::WaterFlags(int32_t x, int32_t y)
{
    const uint32_t word = Landscape::Get().ShipWords()[CellOf(x, y)];
    if (word < 0xC000u) {
        return 0;
    }
    return word - 0xC000u;
}

/* 0x581210 (stdcall; ret 8): with x8 = (x is a multiple of 8) and y8 = (y is a multiple of 8): 0 when both; else x when y is even
   and x8; else y when x is even and y8; else 0 */
uint32_t CellProperty::XOrY(int32_t x, int32_t y)
{
    const uint32_t x8 = (static_cast<uint32_t>(x) & 7u) == 0 ? 1u : 0u;
    const uint32_t y8 = (static_cast<uint32_t>(y) & 7u) == 0 ? 1u : 0u;
    if ((x8 & y8) != 0) {
        return 0;
    }
    if (((~static_cast<uint32_t>(y)) & x8 & 1u) != 0) {
        return static_cast<uint32_t>(x);
    }
    if (((~static_cast<uint32_t>(x)) & y8 & 1u) != 0) {
        return static_cast<uint32_t>(y);
    }
    return 0;
}

/* 0x580840 (stdcall; ret 8): the record of the block of (x, y) is at 0x7DB3A8 + 42 * BlockOf. The mode global above zero selects the
 * byte at +0x1F + mode; else the byte at +0x27 */
uint32_t CellProperty::RecordByteForMode(int32_t x, int32_t y)
{
    const game::map::MapSector &sector = game::map::MapSector::Record(BlockOf(x, y));
    const int32_t mode    = ::game::map::CellProperty::InGameMode();
    if (mode > 0) {
        return sector.Bucket(static_cast<uint32_t>(mode) - 1u); /* the byte at +0x1F + mode, i.e. +0x20 + (mode - 1) */
    }
    return sector.flags;
}

/* 0x580890 (stdcall; ret 8): the word at 0x7DB3A8 + 42 * BlockOf + 2 * mode (the original's index is 21 * block + mode in words) */
uint32_t CellProperty::RecordWordForMode(int32_t x, int32_t y)
{
    const uint32_t mode = static_cast<uint32_t>(::game::map::CellProperty::InGameMode());
    return game::map::MapSector::Record(BlockOf(x, y)).Word(mode);
}

namespace {

/* the catapult index of the cell (0x580910 and 0x580950): the word of the cell in the table at 0x9A4128 when it is below 0x8000;
   else 0 */
uint32_t CatapultTileIndex(int32_t x, int32_t y)
{
    const uint16_t *table = CTiling::TileIdGrid(1);
    const uint32_t word   = table[CellOf(x, y)];
    return word < 0x8000u ? word : 0u;
}

/* the pointer at 0x7792A0 to the game's script manager (CGameScriptManager::OfGameRun); read here so that the map code does not
   include the scripting layer */
uint8_t *GameScriptManagerPointer()
{
    return reinterpret_cast<uint8_t *&>(game::script::CGameScriptManager::OfGameRun());
}

} /* namespace */

/* 0x5808D0 (stdcall; ret 8): the cell word when it is not zero, through KindEightIdOrZero (cdecl 0x402D90); else 0 */
uint32_t CellProperty::BuildingId(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().CellWords()[CellOf(x, y)];
    if (id == 0) {
        return 0;
    }
    return game::simulation::CObjectList::KindEightIdOrZero(id);
}

/* 0x580910 (stdcall; ret 8; name is the table text): the sector (+4) of the tile record at the catapult index of the cell */
uint32_t CellProperty::CatapultSectorId(int32_t x, int32_t y)
{
    return TileRecord::At(CatapultTileIndex(x, y)).Sector();
}

/* 0x580950 (stdcall; ret 8): the catapult index of the cell */
uint32_t CellProperty::CatapultTileId(int32_t x, int32_t y)
{
    return CatapultTileIndex(x, y);
}

/* 0x580990 (stdcall; ret 8): the object-store word of the cell (table 0x6829A4), zero-extended */
uint32_t CellProperty::DecoObjectId(int32_t x, int32_t y)
{
    return Landscape::Get().ObjectStore()[CellOf(x, y)];
}

/* 0x5809C0 (stdcall; ret 8): the eco sector (+6) of the tile record at the territory word of the cell (table 0x9A4124) */
uint32_t CellProperty::EcoSectorId(int32_t x, int32_t y)
{
    return TileRecord::At(Landscape::Get().TerritoryIndex()[CellOf(x, y)]).EcoSector();
}

/* 0x5809F0 (stdcall; ret 8): x >> 4 when the low nibble of x is zero; else y >> 4 when the low nibble of y is zero; else 0 */
int32_t CellProperty::SquareBorders(int32_t x, int32_t y)
{
    if ((static_cast<uint32_t>(x) & 15u) == 0) {
        return x >> 4;
    }
    if ((static_cast<uint32_t>(y) & 15u) == 0) {
        return y >> 4;
    }
    return 0;
}

/* 0x580A30 (stdcall; ret 8): 0 when flag bit 0 of the cell is set or its cell word is 0; else the signed byte +0x44 of the object
   of the word, plus 10 */
int32_t CellProperty::EntityDir(int32_t x, int32_t y)
{
    const uint32_t cell = CellOf(x, y);
    if ((Landscape::Get().CellFlags()[cell] & 1u) != 0) {
        return 0;
    }
    const uint32_t id = Landscape::Get().CellWords()[cell];
    if (id == 0) {
        return 0;
    }
    const int8_t *object = reinterpret_cast<const int8_t *>(ObjectOfId(id));
    return static_cast<int32_t>(object[kEntityDirOffset]) + kEntityDirBias;
}

/* 0x580A80 (stdcall; ret 8): when the object of the cell word has kind 1 (byte +0x0A), the signed byte +4 of the block at +0x64 of
   that object; else 0 */
int32_t CellProperty::EntityTask(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().CellWords()[CellOf(x, y)];
    const uint8_t *object = reinterpret_cast<const uint8_t *>(ObjectOfId(id));
    if (object == nullptr || object[kLogicUpdateKindOffset] != kLogicUpdateKind) {
        return 0;
    }
    const int8_t *block = *reinterpret_cast<const int8_t *const *>(object + kEntityTaskBlockOffset);
    return static_cast<int32_t>(block[kEntityTaskByteOffset]);
}

/* 0x580B20 (stdcall; ret 8): bit 2 of the cell flags (the original reads the flag byte at 0x681CF0 + y * W + x and shifts) */
uint32_t CellProperty::FlagBit2(int32_t x, int32_t y)
{
    return CellFlagBit(x, y, 2);
}

/* 0x580AC0 (stdcall; ret 8): the cell word (0 gives 0); the object of that word cast by __RTDynamicCast to the class at 0x62C198
   (from IEntity); null gives 0; else byte +0x67 of the cast object */
uint32_t CellProperty::CastByte67(int32_t x, int32_t y)
{
    const uint32_t id = Landscape::Get().CellWords()[CellOf(x, y)];
    if (id == 0) {
        return 0;
    }
    void *cast = game::simulation::CastEntity(ObjectOfId(id), game::RttiTypes::CVehicle());
    if (cast == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(reinterpret_cast<const uint8_t *>(cast)[kCastByte67Offset]);
}

/* 0x581AF0 (cdecl; ret 0): the tag byte of a row found by name. The tag must be 0 or an ASCII letter. The first getter of the table
   must be set; the rows are compared from the first one on while the next row's getter is not null. */
bool CellProperty::SetRowTagByName(const char *name, int32_t tag)
{
    if (name == nullptr) {
        return false;
    }
    const uint8_t value = static_cast<uint8_t>(tag);
    const bool letter = (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
    if (value != 0 && !letter) {
        return false;
    }
    PropertyRow *row = PropertyRows();
    if (row->getter == nullptr) {
        return false;
    }
    for (;;) {
        if (StrNiCmp(row->name, name, 0x100u) == 0) {
            row->tag = value;
            return true;
        }
        if (row[1].getter == nullptr) {
            return false;
        }
        ++row;
    }
}

/* 0x581310 (cdecl; one argument: the tag byte; ret 0; returns eax): the getter of the first row of the property table whose tag is
   the argument; 0 when there is none. The row's counter (InGameMode, 0xA325A4) counts the calls for the same row and wraps to 0 at
   the row's cycle length. The row's name is logged through LogLine: "name (counter)" when the cycle length is above 0, else the
   name. A row found by a different index than the last one restarts the counter, and a not-found tag resets the last index to -1
   and the counter to 0. Without a row, a tag other than 0 is looked up in the second table (0x6657D0): the value of its row goes to
   the object of [0x7792A0] + 0xC through 0x47F3A0, and the lookup returns 0. The object at 0x7792A0 is not known (guess: a manager). */
uint32_t CellProperty::LookupRowByTag(uint8_t tag)
{
    PropertyRow *table = PropertyRows();
    if (tag != 0 && table->getter != nullptr) {
        PropertyRow *row = table;
        for (;;) {
            if (row->tag == tag) {
                const int32_t rowIndex = static_cast<int32_t>(row - table);
                int32_t counter;
                if (LastRowIndex() != rowIndex) {
                    LastRowIndex() = rowIndex;
                    counter = 0;
                } else {
                    const int32_t nextCounter = InGameMode() + 1;
                    counter = nextCounter >= static_cast<int32_t>(row->cycleLength) ? 0 : nextCounter;
                }
                InGameMode() = counter;
                if (static_cast<int32_t>(row->cycleLength) > 0) {
                    char buffer[0x400];
                    __builtin_memset(buffer, 0, sizeof buffer);
                    ((int(CC_CDECL *)(char *, size_t, const char *, ...))IAT_PTR(0x005C1770u))(
                        buffer, 0x3FFu, "%s (%i)", row->name, counter);
                    LogLine(buffer);
                } else {
                    LogLine(row->name);
                }
                return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(row->getter));
            }
            if (row[1].getter == nullptr) {
                break;
            }
            ++row;
        }
    }
    LastRowIndex() = -1;
    InGameMode() = 0;
    if (tag == 0) {
        return 0;
    }
    SecondaryPropertyRow *second = SecondaryPropertyRows();
    if (second->value == nullptr) {
        return 0;
    }
    for (;;) {
        if (second->tag == tag) {
            uint8_t *manager = GameScriptManagerPointer();
            void *receiver = *reinterpret_cast<void **>(manager + 0x0C);
            reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(reinterpret_cast<void *>(&game::script::S4R_SLuaHolder_DoString))(receiver, reinterpret_cast<uint32_t>(second->value)); /* 0x47F3A0 */
            return 0;
        }
        if (second[1].value == nullptr) {
            break;
        }
        ++second;
    }
    return 0;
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

uint32_t CC_STDCALL S4R_CellProperty_Fogging(int32_t x, int32_t y)
{
    return game::map::CellProperty::Fogging(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_LogicUpdate(int32_t x, int32_t y)
{
    return game::map::CellProperty::LogicUpdate(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagBlockedLand(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagBlockedLand(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_FlagBuilding(int32_t x, int32_t y)
{
    return game::map::CellProperty::FlagBuilding(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_MoveCosts(int32_t x, int32_t y)
{
    return game::map::CellProperty::MoveCosts(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_ResourceAmount(int32_t x, int32_t y)
{
    return game::map::CellProperty::ResourceAmount(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_ResourceType(int32_t x, int32_t y)
{
    return game::map::CellProperty::ResourceType(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_WarMapEntityWord(int32_t x, int32_t y)
{
    return game::map::CellProperty::WarMapEntityWord(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_WaterCount(int32_t x, int32_t y)
{
    return game::map::CellProperty::WaterCount(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_WalkingState(int32_t x, int32_t y)
{
    return game::map::CellProperty::WalkingState(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_WaterFlags(int32_t x, int32_t y)
{
    return game::map::CellProperty::WaterFlags(x, y);
}

uint32_t CC_STDCALL S4R_CellProperty_XOrY(int32_t x, int32_t y)
{
    return game::map::CellProperty::XOrY(x, y);
}

bool CC_CDECL S4R_CellProperty_SetRowTagByName(const char *name, int32_t tag)
{
    return game::map::CellProperty::SetRowTagByName(name, tag);
}

uint32_t CC_CDECL S4R_CellProperty_LookupRowByTag(uint8_t tag)
{
    const uint32_t getter = game::map::CellProperty::LookupRowByTag(tag);
    S4R_NO_TAIL_JUMP();
    return getter;
}

uint32_t CC_STDCALL S4R_CellProperty_RecordByteForMode(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::RecordByteForMode(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_RecordWordForMode(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::RecordWordForMode(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_BuildingId(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::BuildingId(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_CatapultSectorId(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::CatapultSectorId(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_CatapultTileId(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::CatapultTileId(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_DecoObjectId(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::DecoObjectId(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_EcoSectorId(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::EcoSectorId(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_STDCALL S4R_CellProperty_SquareBorders(int32_t x, int32_t y)
{
    const int32_t r = game::map::CellProperty::SquareBorders(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_STDCALL S4R_CellProperty_EntityDir(int32_t x, int32_t y)
{
    const int32_t r = game::map::CellProperty::EntityDir(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

int32_t CC_STDCALL S4R_CellProperty_EntityTask(int32_t x, int32_t y)
{
    const int32_t r = game::map::CellProperty::EntityTask(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_FlagBit2(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::FlagBit2(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_STDCALL S4R_CellProperty_CastByte67(int32_t x, int32_t y)
{
    const uint32_t r = game::map::CellProperty::CastByte67(x, y);
    S4R_NO_TAIL_JUMP();
    return r;
}
