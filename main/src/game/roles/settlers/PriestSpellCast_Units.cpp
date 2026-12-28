/* PriestSpellCast_Units.cpp - the priest spells that act on units (entries of the spell table at 0x5D79C8, see
   PriestSpellCast.hpp): 0x4B4ED0, 0x4B56E0, 0x4B5700, 0x4B5830, 0x4B5D10, 0x4B5D30, 0x4B5D50, 0x4B5FE0, 0x4B6370, 0x4B6B00
   and 0x4B6B30 */
#include "engine/ExeImage.hpp"
#include "CFutureEvents.hpp"
#include "s4.h"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/PriestSpellCast.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/map/SpiralSearch.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/AlertSlots.hpp"
#include "game/CEffects.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/RaceKind.hpp"

using game::simulation::CObjectList;
using game::simulation::ObjectFlags;
using game::simulation::SettlerKind;

/* the class bits of the searches: the accepted bits of the object's class nibble (meaning of the bits not known) */
#define SPELL_CLASSES_UNITS   0x3C
#define SPELL_CLASSES_UPGRADE 0x1C
#define SPELL_CLASSES_BIT20   0x34
#define SPELL_CLASSES_STRIKE  0xFC

/* the effects (resource ids) of the spells */
#define SPELL_EFFECT_OWN_BIT21    0x36
#define SPELL_EFFECT_STUN         0x2D
#define SPELL_EFFECT_OWN_BIT20    0x22
#define SPELL_EFFECT_ENEMY_BIT22  0x38
#define SPELL_EFFECT_OWN_BIT27    0x38
#define SPELL_EFFECT_LIGHTNING    0x36
#define SPELL_EFFECT_CONVERT      0x37
#define SPELL_EFFECT_TELEPORT     0x37
#define SPELL_EFFECT_TELEPORT_END 0x3F /* an area effect (the second argument) */
#define SPELL_EFFECT_UPGRADE      0x29
#define SPELL_EFFECT_UPGRADE_END  0x51 /* an area effect */
#define SPELL_EFFECT_DISARM       0x37

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the walker's virtual slot 5, through the entity (0x47A050; thiscall, one argument: a cell; ret 4; al). Not rebuilt. */
const uint32_t kWalkerSlot5Address = EXE_ADDRESS(0x0047A050);

/* the role ids of the soldiers that ConvertEnemySoldiers takes (CSettler's role, slot 18): the soldier and the squad
   leader (the leader's id comes from RoleCatalog, not from a rebuilt RoleId()) */
constexpr uint32_t kSoldierRoleId = static_cast<uint32_t>(game::roles::SettlerRoleId::SOLDIER);
constexpr uint32_t kSquadLeaderRoleId = static_cast<uint32_t>(game::roles::SettlerRoleId::SQUAD_LEADER);

/* the kind a converted soldier gets (the byte table 0x4B5980 and its jump table 0x4B596C): swordsmen, bowmen and squad
   leaders keep theirs, the race's own units become the Roman medic of the same level, anything else is left alone
   (No_settler) */
SettlerKind ConvertedKind(SettlerKind kind)
{
    switch (kind) {
    case SettlerKind::Swordsman_01:
    case SettlerKind::Swordsman_02:
    case SettlerKind::Swordsman_03:
    case SettlerKind::Bowman_01:
    case SettlerKind::Bowman_02:
    case SettlerKind::Bowman_03:
    case SettlerKind::Squadleader:
        return kind;
    case SettlerKind::Medic_01:
    case SettlerKind::Axewarrior_01:
    case SettlerKind::Blowgunwarrior_01:
    case SettlerKind::Backpackcatapultist_01:
        return SettlerKind::Medic_01;
    case SettlerKind::Medic_02:
    case SettlerKind::Axewarrior_02:
    case SettlerKind::Blowgunwarrior_02:
    case SettlerKind::Backpackcatapultist_02:
        return SettlerKind::Medic_02;
    case SettlerKind::Medic_03:
    case SettlerKind::Axewarrior_03:
    case SettlerKind::Blowgunwarrior_03:
    case SettlerKind::Backpackcatapultist_03:
        return SettlerKind::Medic_03;
    default:
        return SettlerKind::No_settler;
    }
}

/* the kind of the next level (the byte table 0x4B652C and its jump table 0x4B64F0): the catapultists are replaced by their
   own kind, a soldier of the third level and any other kind are left alone (No_settler) */
SettlerKind UpgradedKind(SettlerKind kind)
{
    switch (kind) {
    case SettlerKind::Swordsman_01:
    case SettlerKind::Swordsman_02:
    case SettlerKind::Bowman_01:
    case SettlerKind::Bowman_02:
    case SettlerKind::Medic_01:
    case SettlerKind::Medic_02:
    case SettlerKind::Axewarrior_01:
    case SettlerKind::Axewarrior_02:
    case SettlerKind::Blowgunwarrior_01:
    case SettlerKind::Blowgunwarrior_02:
        return static_cast<SettlerKind>(static_cast<uint16_t>(kind) + 1);
    case SettlerKind::Backpackcatapultist_01:
    case SettlerKind::Backpackcatapultist_02:
    case SettlerKind::Backpackcatapultist_03:
        return kind;
    default:
        return SettlerKind::No_settler;
    }
}

}

void PriestSpellCast::SendLogicMessage(int32_t message, int32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    game::simulation::CLogic::Current()->futureEvents->CallSchedule(static_cast<FutureEventKind>(message), static_cast<uint32_t>(a), b, c, d);
}

int32_t PriestSpellCast::NoSpell()
{
    return 0;
}

int32_t PriestSpellCast::MarkOwnUnitsBit21()
{
    return AffectInArea(game::ai::AIMaskTables::PlayerMasks()[player], SPELL_CLASSES_UNITS, ObjectFlags::Bit21,
                        SPELL_EFFECT_OWN_BIT21, 0);
}

int32_t PriestSpellCast::StunEnemies()
{
    return AffectInArea(game::ai::AIMaskTables::SearchMasks()[player], SPELL_CLASSES_UNITS, ObjectFlags::Stunned, SPELL_EFFECT_STUN,
                        0);
}

int32_t PriestSpellCast::MarkOwnUnitsBit20()
{
    return AffectInArea(game::ai::AIMaskTables::PlayerMasks()[player], SPELL_CLASSES_BIT20, ObjectFlags::SettlerTask, SPELL_EFFECT_OWN_BIT20, 0);
}

int32_t PriestSpellCast::MarkEnemiesBit22()
{
    return AffectInArea(game::ai::AIMaskTables::SearchMasks()[player], SPELL_CLASSES_UNITS, ObjectFlags::Bit22,
                        SPELL_EFFECT_ENEMY_BIT22, 0);
}

int32_t PriestSpellCast::MarkOwnPlayerUnitsBit27()
{
    /* the bit of the player alone: (1 << player) >> 1, a signed shift as in the original */
    const uint32_t mask = static_cast<uint32_t>(static_cast<int32_t>(1u << (player & 31)) >> 1);
    return AffectInArea(mask, SPELL_CLASSES_UNITS, ObjectFlags::Bit27, SPELL_EFFECT_OWN_BIT27, 0);
}

int32_t PriestSpellCast::StrikeWithLightning()
{
    int32_t minDamage = LightningBoltDamageMin();
    if (minDamage <= 0)
        minDamage = 1;
    const int32_t maxDamage = LightningBoltDamageMax();
    const uint32_t range = maxDamage >= minDamage ? static_cast<uint32_t>(maxDamage - minDamage + 1) : 1u;

    game::map::SpiralSearch search;
    search.index = 0;
    search.x = x;
    search.y = y;
    search.count = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(tableValue));
    search.mask = game::ai::AIMaskTables::SearchMasks()[player];
    search.limit = SPELL_CLASSES_STRIKE;

    int32_t struck = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        const uint32_t draw = game::CGameType::Running().NextRandom();
        const int32_t damage = static_cast<int32_t>((draw >> 16) % range) + minDamage;
        if (found->Player() == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer()))
            game::AlertSlots::Instance().Add(found->pos.X(), found->pos.Y());
        found->CallSubHealth(damage);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_LIGHTNING, 0, search.foundX, search.foundY, 0, 0,
                                                                         0);
        if (++struck >= amount)
            break;
    }
    return struck;
}

int32_t PriestSpellCast::ConvertEnemySoldiers()
{
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[player];
    game::map::SpiralSearch search;
    search.Init(x, y, static_cast<uint32_t>(tableValue));
    search.mask = enemies;
    search.limit = SPELL_CLASSES_UNITS;

    int32_t converted = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        if (found->kind != game::simulation::ObjectKind::Settler)
            continue;
        const uint32_t roleId = static_cast<game::simulation::CSettler *>(found)->role->CallRoleId();
        if (roleId != kSoldierRoleId && roleId != kSquadLeaderRoleId)
            continue;
        const SettlerKind newKind = ConvertedKind(found->settlerKind);
        if (newKind == SettlerKind::No_settler)
            continue;
        found->CallGetHealth(); /* the original calls it and drops the result */
        found->RemoveFlag(ObjectFlags::Visible);
        game::simulation::CMapObjectMgr::Current()->Kill(found->id, 0);
        game::simulation::CSettlers::Instance().AddSettler(static_cast<unsigned>(search.foundX), static_cast<unsigned>(search.foundY),
                                                           static_cast<unsigned>(player), static_cast<unsigned>(newKind), 2);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_CONVERT, 0, search.foundX, search.foundY, 0, 0,
                                                                         0);
        if (++converted >= amount)
            break;
    }
    return converted;
}

int32_t PriestSpellCast::TeleportEnemies()
{
    const uint32_t enemies = game::ai::AIMaskTables::SearchMasks()[player];
    if (id == 0)
        return 0;
    game::simulation::ObjectBase *caster = CObjectList::Instance()[id];
    const int32_t casterX = caster->pos.X();
    const int32_t casterY = caster->pos.Y();

    game::map::SpiralSearch search;
    search.Init(casterX, casterY, static_cast<uint32_t>(tableValue));
    search.mask = enemies;
    search.limit = SPELL_CLASSES_UNITS;

    game::simulation::ObjectBase *found;
    if (static_cast<uint8_t>(search.Step(&found)) == 0)
        return 0;

    int32_t moved = 0;
    do {
        game::simulation::ObjectBase *unit = found;
        /* the same offset from (x, y) as the unit has from the caster; the ring of radius 4 around it */
        const int32_t targetX = unit->pos.X() - casterX + x;
        const int32_t targetY = unit->pos.Y() - casterY + y;
        ForEachCell(targetX, targetY, 4, [&](int32_t cellX, int32_t cellY, int32_t cell) {
            using WalkerSlot5Fn = uint8_t (CC_THISCALL *)(void *, int32_t);
            if (reinterpret_cast<WalkerSlot5Fn>(kWalkerSlot5Address)(unit, cell) == 0)
                return true;
            if (static_cast<uint8_t>(static_cast<game::simulation::MovingEntity *>(unit)->WalkerSlot6(cell)) == 0)
                return true;
            if (static_cast<int>(unit->pos) == static_cast<int>(game::map::MapPosition::Pack(cellX, cellY)))
                return true;
            const int32_t oldX = unit->pos.X();
            const int32_t oldY = unit->pos.Y();
            const int32_t variant = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3);
            game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_TELEPORT, 0, oldX, oldY, variant, 0, 0);
            game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_TELEPORT, 0, cellX, cellY, variant, 0, 0);
            game::simulation::CSettlers::Instance().AddSettler(static_cast<unsigned>(cellX), static_cast<unsigned>(cellY),
                                                               unit->Player(), unit->type, 2);
            unit->RemoveFlag(ObjectFlags::Visible);
            game::simulation::CMapObjectMgr::Current()->Kill(unit->id, 0);
            ++moved;
            return false;
        });
        if (moved >= amount)
            break;
    } while (static_cast<uint8_t>(search.Step(&found)) != 0);

    if (moved > 0) {
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(0, SPELL_EFFECT_TELEPORT_END, casterX, casterY, 0, 0, 0);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(0, SPELL_EFFECT_TELEPORT_END, x, y, 0, 0, 0);
    }
    return moved;
}

int32_t PriestSpellCast::UpgradeSoldiers()
{
    const uint32_t ownTeam = game::ai::AIMaskTables::PlayerMasks()[player];
    game::map::SpiralSearch search;
    search.Init(x, y, static_cast<uint32_t>(tableValue));
    search.mask = ownTeam;
    search.limit = SPELL_CLASSES_UPGRADE;

    int32_t upgraded = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        const SettlerKind newKind = UpgradedKind(found->settlerKind);
        if (newKind == SettlerKind::No_settler)
            continue;
        found->RemoveFlag(ObjectFlags::Visible);
        const unsigned owner = found->Player();
        game::simulation::CMapObjectMgr::Current()->Kill(found->id, 0);
        game::simulation::CSettlers::Instance().AddSettler(static_cast<unsigned>(search.foundX), static_cast<unsigned>(search.foundY),
                                                           owner, static_cast<unsigned>(newKind), 2);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_UPGRADE, 0, found->pos.X(), found->pos.Y(), 0, 0,
                                                                         0);
        if (++upgraded >= amount)
            break;
    }
    if (upgraded > 0)
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(0, SPELL_EFFECT_UPGRADE_END, x, y, 0, 0, 0);
    return upgraded;
}

int32_t PriestSpellCast::DisarmEnemies()
{
    game::map::SpiralSearch search;
    search.index = 0;
    search.x = x;
    search.y = y;
    search.count = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(tableValue));
    search.mask = game::ai::AIMaskTables::SearchMasks()[player];
    search.limit = SPELL_CLASSES_UNITS;

    int32_t disarmed = 0;
    game::simulation::ObjectBase *found;
    while (static_cast<uint8_t>(search.Step(&found)) != 0) {
        const game::simulation::ObjectClass flagClass = found->FlagClass();
        const game::RaceKind unitRace = found->Race();
        if (unitRace == game::RaceKind::DarkTribe) {
            if (flagClass == game::simulation::ObjectClass::Swordsman || flagClass == game::simulation::ObjectClass::Bowman)
                game::simulation::CMapObjectMgr::Current()->Kill(found->id, 0);
            continue;
        }
        const int32_t unitX = found->pos.X();
        const int32_t unitY = found->pos.Y();
        const unsigned owner = found->Player();
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_DISARM, 0, unitX, unitY, 5, 0, 0);
        found->RemoveFlag(ObjectFlags::Visible);
        game::simulation::CMapObjectMgr::Current()->Kill(found->id, 0);

        /* the weapon, by the unit's ObjectClass and, for a SpecialUnit, its race */
        int32_t good = -1;
        if (flagClass == game::simulation::ObjectClass::Swordsman) {
            good = 0x22;
        } else if (flagClass == game::simulation::ObjectClass::Bowman) {
            good = 8;
        } else if (flagClass == game::simulation::ObjectClass::SpecialUnit) {
            switch (unitRace) {
            case game::RaceKind::Romans:  good = 0x22; break;
            case game::RaceKind::Vikings: good = 5; break;
            case game::RaceKind::Mayans:  good = 6; break;
            case game::RaceKind::Trojans: good = 0x26; break;
            default: break;
            }
        }
        if (good >= 0)
            game::simulation::CPileManager::Instance()->Create(unitX, unitY, static_cast<uint8_t>(good), 1, 3, 0, 0, 0, 0);
        game::simulation::CSettlers::Instance().AddSettler(static_cast<unsigned>(unitX), static_cast<unsigned>(unitY), owner,
                                                           static_cast<unsigned>(SettlerKind::Carrier), 0);
        if (++disarmed >= amount)
            break;
    }
    return disarmed;
}

}
}
}

/* the hook entries (thiscall, no argument) */
CC_THISCALL int32_t S4R_PriestSpellCast_NoSpell(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->NoSpell();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_MarkOwnUnitsBit21(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->MarkOwnUnitsBit21();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_StunEnemies(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->StunEnemies();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_MarkOwnUnitsBit20(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->MarkOwnUnitsBit20();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_MarkEnemiesBit22(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->MarkEnemiesBit22();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_MarkOwnPlayerUnitsBit27(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->MarkOwnPlayerUnitsBit27();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_StrikeWithLightning(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->StrikeWithLightning();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_ConvertEnemySoldiers(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->ConvertEnemySoldiers();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_TeleportEnemies(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->TeleportEnemies();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_UpgradeSoldiers(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->UpgradeSoldiers();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_DisarmEnemies(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->DisarmEnemies();
    S4R_NO_TAIL_JUMP();
    return result;
}
