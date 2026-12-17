/**
 * @file CGoodTransportPriority.cpp
 * @brief CGoodTransportPriority
 * @details
 *   Hooks: the constructor 0x4A5A60, the four tribe tables 0x4A5AE0, 0x4A5C20, 0x4A5D70, 0x4A5ED0, StampValue 0x4A5900, the listing of the goods in priority order 0x4A5910 and the change of one good's priority 0x4A5990. The save 0x4A5700 and its reader Read 0x4A57D0 too.
 *   Selftest against the original code: `tools\test\priority_selftest.py`.
 */
#include "msvc6.h"
#include "game/ecosector/CGoodTransportPriority.hpp"
#include "game/ecosector/TransportPriorityVars.hpp"

namespace game::ecosector {

namespace {

using Good = game::simulation::GoodKind;
using Tribe = game::simulation::TribeKind;
using Vars = TransportPriorityVars;

/* the vtable of the class (RTTI CGoodTransportPriority) */
void *const kVtable = reinterpret_cast<void *>(0x005D7298);

}

/* what the four tables share: every good to 0, the tribe's goods to the value of their variable (the original reads
   the low word), the number of them to count */
template <int N> void CGoodTransportPriority::Fill(const Entry (&rows)[N])
{
    for (uint16_t &value : priority)
        value = 0;
    for (const Entry &row : rows)
        priority[static_cast<int>(row.good)] = static_cast<uint16_t>(row.var.m_value);
    count = N;
}

/* 0x4A5AE0 */
void CGoodTransportPriority::FillRomans()
{
    const Entry rows[] = {
        {Good::Ammo,    Vars::RomanAmmo()},
        {Good::Armor,   Vars::RomanArmor()},
        {Good::Axe,     Vars::RomanAxe()},
        {Good::Board,   Vars::RomanBoard()},
        {Good::Bow,     Vars::RomanBow()},
        {Good::Bread,   Vars::RomanBread()},
        {Good::Coal,    Vars::RomanCoal()},
        {Good::Fish,    Vars::RomanFish()},
        {Good::Flour,   Vars::RomanFlour()},
        {Good::Goldbar, Vars::RomanGoldbar()},
        {Good::Goldore, Vars::RomanGoldore()},
        {Good::Grain,   Vars::RomanGrain()},
        {Good::Hammer,  Vars::RomanHammer()},
        {Good::Ironbar, Vars::RomanIronbar()},
        {Good::Ironore, Vars::RomanIronore()},
        {Good::Log,     Vars::RomanLog()},
        {Good::Meat,    Vars::RomanMeat()},
        {Good::Pickaxe, Vars::RomanPickaxe()},
        {Good::Rod,     Vars::RomanRod()},
        {Good::Saw,     Vars::RomanSaw()},
        {Good::Scythe,  Vars::RomanScythe()},
        {Good::Sheep,   Vars::RomanSheep()},
        {Good::Shovel,  Vars::RomanShovel()},
        {Good::Stone,   Vars::RomanStone()},
        {Good::Sulfur,  Vars::RomanSulfur()},
        {Good::Sword,   Vars::RomanSword()},
        {Good::Water,   Vars::RomanWater()},
        {Good::Wine,    Vars::RomanWine()},
    };
    Fill(rows);
}

/* 0x4A5C20 */
void CGoodTransportPriority::FillVikings()
{
    const Entry rows[] = {
        {Good::Armor,     Vars::VikingArmor()},
        {Good::Axe,       Vars::VikingAxe()},
        {Good::Battleaxe, Vars::VikingBattleaxe()},
        {Good::Board,     Vars::VikingBoard()},
        {Good::Bow,       Vars::VikingBow()},
        {Good::Bread,     Vars::VikingBread()},
        {Good::Coal,      Vars::VikingCoal()},
        {Good::Fish,      Vars::VikingFish()},
        {Good::Flour,     Vars::VikingFlour()},
        {Good::Goldbar,   Vars::VikingGoldbar()},
        {Good::Goldore,   Vars::VikingGoldore()},
        {Good::Grain,     Vars::VikingGrain()},
        {Good::Hammer,    Vars::VikingHammer()},
        {Good::Honey,     Vars::VikingHoney()},
        {Good::Ironbar,   Vars::VikingIronbar()},
        {Good::Ironore,   Vars::VikingIronore()},
        {Good::Log,       Vars::VikingLog()},
        {Good::Mead,      Vars::VikingMead()},
        {Good::Meat,      Vars::VikingMeat()},
        {Good::Pickaxe,   Vars::VikingPickaxe()},
        {Good::Pig,       Vars::VikingPig()},
        {Good::Rod,       Vars::VikingRod()},
        {Good::Saw,       Vars::VikingSaw()},
        {Good::Scythe,    Vars::VikingScythe()},
        {Good::Shovel,    Vars::VikingShovel()},
        {Good::Stone,     Vars::VikingStone()},
        {Good::Sulfur,    Vars::VikingSulfur()},
        {Good::Sword,     Vars::VikingSword()},
        {Good::Water,     Vars::VikingWater()},
    };
    Fill(rows);
}

/* 0x4A5D70 */
void CGoodTransportPriority::FillMayans()
{
    const Entry rows[] = {
        {Good::Agave,     Vars::MayaAgave()},
        {Good::Armor,     Vars::MayaArmor()},
        {Good::Axe,       Vars::MayaAxe()},
        {Good::Blowgun,   Vars::MayaBlowgun()},
        {Good::Board,     Vars::MayaBoard()},
        {Good::Bow,       Vars::MayaBow()},
        {Good::Bread,     Vars::MayaBread()},
        {Good::Coal,      Vars::MayaCoal()},
        {Good::Fish,      Vars::MayaFish()},
        {Good::Flour,     Vars::MayaFlour()},
        {Good::Goat,      Vars::MayaGoat()},
        {Good::Goldbar,   Vars::MayaGoldbar()},
        {Good::Goldore,   Vars::MayaGoldore()},
        {Good::Grain,     Vars::MayaGrain()},
        {Good::Gunpowder, Vars::MayaGunpowder()},
        {Good::Hammer,    Vars::MayaHammer()},
        {Good::Ironbar,   Vars::MayaIronbar()},
        {Good::Ironore,   Vars::MayaIronore()},
        {Good::Log,       Vars::MayaLog()},
        {Good::Meat,      Vars::MayaMeat()},
        {Good::Pickaxe,   Vars::MayaPickaxe()},
        {Good::Rod,       Vars::MayaRod()},
        {Good::Saw,       Vars::MayaSaw()},
        {Good::Scythe,    Vars::MayaScythe()},
        {Good::Shovel,    Vars::MayaShovel()},
        {Good::Stone,     Vars::MayaStone()},
        {Good::Sulfur,    Vars::MayaSulfur()},
        {Good::Sword,     Vars::MayaSword()},
        {Good::Tequila,   Vars::MayaTequila()},
        {Good::Water,     Vars::MayaWater()},
    };
    Fill(rows);
}

/* 0x4A5ED0 */
void CGoodTransportPriority::FillTrojans()
{
    const Entry rows[] = {
        {Good::Armor,            Vars::TrojanArmor()},
        {Good::Axe,              Vars::TrojanAxe()},
        {Good::Board,            Vars::TrojanBoard()},
        {Good::Bow,              Vars::TrojanBow()},
        {Good::Bread,            Vars::TrojanBread()},
        {Good::Coal,             Vars::TrojanCoal()},
        {Good::Fish,             Vars::TrojanFish()},
        {Good::Flour,            Vars::TrojanFlour()},
        {Good::Goldbar,          Vars::TrojanGoldbar()},
        {Good::Goldore,          Vars::TrojanGoldore()},
        {Good::Grain,            Vars::TrojanGrain()},
        {Good::Hammer,           Vars::TrojanHammer()},
        {Good::Ironbar,          Vars::TrojanIronbar()},
        {Good::Ironore,          Vars::TrojanIronore()},
        {Good::Log,              Vars::TrojanLog()},
        {Good::Meat,             Vars::TrojanMeat()},
        {Good::Pickaxe,          Vars::TrojanPickaxe()},
        {Good::Rod,              Vars::TrojanRod()},
        {Good::Saw,              Vars::TrojanSaw()},
        {Good::Scythe,           Vars::TrojanScythe()},
        {Good::Shovel,           Vars::TrojanShovel()},
        {Good::Stone,            Vars::TrojanStone()},
        {Good::Sulfur,           Vars::TrojanSulfur()},
        {Good::Sword,            Vars::TrojanSword()},
        {Good::Water,            Vars::TrojanWater()},
        {Good::Backpackcatapult, Vars::TrojanBackpackcatapult()},
        {Good::Goose,            Vars::TrojanGoose()},
        {Good::Explosivearrow,   Vars::TrojanExplosivearrow()},
        {Good::Sunfloweroil,     Vars::TrojanSunfloweroil()},
        {Good::Sunflower,        Vars::TrojanSunflower()},
    };
    Fill(rows);
}

/* 0x4A5A60 */
CGoodTransportPriority *CGoodTransportPriority::Construct(Tribe tribe)
{
    vtable = kVtable;
    switch (tribe) {
    case Tribe::Romans:  FillRomans(); break;
    case Tribe::Vikings: FillVikings(); break;
    case Tribe::Mayans:  FillMayans(); break;
    case Tribe::Trojans: FillTrojans(); break;
    default:             break;   /* DarkTribe and values above 4: no table */
    }
    ready = 1;
    return this;
}

/* 0x4A5900 */
uint32_t CGoodTransportPriority::StampValue() const
{
    return GAME_VAR(const uint32_t, 0x00650224);
}

/* 0x4A5910: count times, the good with the lowest value above the one written last; of equal values the highest good id.
   A round that finds none leaves its element of out alone */
int CGoodTransportPriority::GoodsByPriority(Good *out) const
{
    int previous = 0;
    for (int place = 0; place < count; place++) {
        int found = -1;
        int lowest = 0xFFFF;
        for (int good = 0; good < game::simulation::kGoodKindCount; good++) {
            if (priority[good] > previous && priority[good] <= lowest) {
                lowest = priority[good];
                found = good;
            }
        }
        if (found >= 0) {
            out[place] = static_cast<Good>(found);
            previous = priority[found];
        }
    }
    return count;
}

/* 0x4A5990 */
void CGoodTransportPriority::ChangePriority(Good good, int change)
{
    int index = static_cast<int>(good);
    if (index <= 0 || index >= game::simulation::kGoodKindCount)
        return;
    uint16_t &own = priority[index];

    if (change == kToBack) {
        for (uint16_t &value : priority)
            if (value > own)
                value--;
        own = static_cast<uint16_t>(count);
    } else if (change == kToFront) {
        for (uint16_t &value : priority)
            if (value > 0 && value < own)
                value++;
        own = 1;
    } else {
        int wanted = own + change;
        int other = -1;
        for (int i = 0; i < game::simulation::kGoodKindCount && other == -1; i++)
            if (priority[i] == wanted)
                other = i;
        if (other <= 0)
            return;
        priority[other] = own;
        own = static_cast<uint16_t>(own + change);
    }
}

}

using game::ecosector::CGoodTransportPriority;

/* 0x408740 (thiscall, one stack argument: the stream): the base record, the stamp of the object through its virtual
   StampValue; not rebuilt */
#define CGOODTRANSPORTPRIORITY_WRITE_STAMP_ADDR 0x00408740u

/* 0x4A5700 (thiscall, ret 4; vtable slot 1): the base record (0x408740), then ' ' 1 ' ', ' ' ready ' ' (the bool, its
   low byte), ' ' count ' ' (int), ' ' 2 ' ', ' ' 43 ' ' (the goods, unsigned), and for each good ' ' priority ' '
   (uint16) */
void CGoodTransportPriority::Save(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)CGOODTRANSPORTPRIORITY_WRITE_STAMP_ADDR)(this, &stream);

    stream << ' ' << 1u << ' ';
    stream << ' ';
    stream.OutBoolByte(ready);
    stream << ' ';
    stream << ' ' << static_cast<int>(count) << ' ';
    stream << ' ' << 2u << ' ';
    stream << ' ' << static_cast<unsigned>(game::simulation::kGoodKindCount) << ' ';
    for (uint16_t value : priority)
        stream << ' ' << value << ' ';
}

/* operator>>(unsigned long &) (0x5C1578): the stamp of the record, which the reader drops */
static msvc6::IStream &InStamp(msvc6::IStream &s, uint32_t *p)
{
    return *(msvc6::IStream *)((void *(CC_THISCALL *)(void *, uint32_t *))IAT_PTR(0x005C1578))(&s, p);
}

/* the version error of the original: the exception object is built by 0x404200 and thrown with CBBException's throw
   info (0x60C650), the same pattern as CAIMain_Save.cpp */
static __attribute__((noinline)) void ThrowPriorityVersionError()
{
    unsigned char ex[0x100];
    ((void (CC_THISCALL *)(void *))0x00404200)(ex);
    ((void (CC_CDECL *)(void *, const void *))0x005B0280)(ex, reinterpret_cast<const void *>(0x0060C650));
}

/* 0x4A57D0 (thiscall, ret 4): the reader of Save. The stamp (dropped), the version (1, else the throw), ready (bool),
   count (int), the marker (unsigned, not checked) and the number of goods (unsigned). Up to 43 goods are read into
   priority; a larger number goes through a buffer of 2 bytes each, whose first 43 entries are copied. Returns this. */
CGoodTransportPriority *CGoodTransportPriority::Read(msvc6::IStream &stream)
{
    vtable = kVtable;
    uint32_t stamp = 0;
    InStamp(stream, &stamp);
    uint32_t version = 0;
    stream >> &version;
    if (version != 1)
        ThrowPriorityVersionError();
    stream >> reinterpret_cast<bool *>(&ready);
    stream >> &count;
    uint32_t marker = 0;
    stream >> &marker;
    uint32_t goods = 0;
    stream >> &goods;
    if (goods <= static_cast<uint32_t>(game::simulation::kGoodKindCount)) {
        for (uint32_t i = 0; i < goods; ++i)
            stream >> &priority[i];
    } else {
        uint16_t *buffer = static_cast<uint16_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(goods * 2u));
        for (uint32_t i = 0; i < goods; ++i)
            stream >> &buffer[i];
        for (int i = 0; i < game::simulation::kGoodKindCount; ++i)
            priority[i] = buffer[i];
        ((void (CC_CDECL *)(void *))0x005AFEF6)(buffer);
    }
    return this;
}

/* hook entries */
CGoodTransportPriority *CC_THISCALL S4R_CGoodTransportPriority_Ctor(CGoodTransportPriority *self, game::simulation::TribeKind tribe)
{
    return self->Construct(tribe);
}

void CC_THISCALL S4R_CGoodTransportPriority_Romans(CGoodTransportPriority *self)  { self->FillRomans(); }
void CC_THISCALL S4R_CGoodTransportPriority_Vikings(CGoodTransportPriority *self) { self->FillVikings(); }
void CC_THISCALL S4R_CGoodTransportPriority_Mayans(CGoodTransportPriority *self)  { self->FillMayans(); }
void CC_THISCALL S4R_CGoodTransportPriority_Trojans(CGoodTransportPriority *self) { self->FillTrojans(); }

uint32_t CC_THISCALL S4R_CGoodTransportPriority_StampValue(const CGoodTransportPriority *self) { return self->StampValue(); }

int CC_THISCALL S4R_CGoodTransportPriority_GoodsByPriority(const CGoodTransportPriority *self, game::simulation::GoodKind *out)
{
    return self->GoodsByPriority(out);
}

void CC_THISCALL S4R_CGoodTransportPriority_ChangePriority(CGoodTransportPriority *self, game::simulation::GoodKind good, int change)
{
    self->ChangePriority(good, change);
}

void CC_THISCALL S4R_CGoodTransportPriority_Save(CGoodTransportPriority *self, msvc6::OStream *stream)
{
    self->Save(*stream);
    S4R_NO_TAIL_JUMP();
}

CGoodTransportPriority *CC_THISCALL S4R_CGoodTransportPriority_Read(CGoodTransportPriority *self, msvc6::IStream *stream)
{
    CGoodTransportPriority *result = self->Read(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}
