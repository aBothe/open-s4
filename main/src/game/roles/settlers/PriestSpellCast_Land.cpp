/* PriestSpellCast_Land.cpp - the priest spells that act on the land (entries of the spell table at 0x5D79C8, see
   PriestSpellCast.hpp): 0x4B5340, 0x4B5500, 0x4B59B0, 0x4B5EA0, 0x4B6550, 0x4B6710 and 0x4B6CF0 */
#include "config/MagicConfigTables.hpp"
#include "s4.h"
#include "game/roles/settlers/CPriestRole.hpp"
#include "game/roles/settlers/PriestSpellCast.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "config/TStaticConfigIntArray.hpp"
#include "game/CEffects.hpp"
#include "game/CGameType.hpp"
#include "game/RttiTypes.hpp"
#include "msvc6_runtime.hpp"

using game::simulation::CObjectList;
using game::simulation::ObjectFlags;

/* the deco object kind of PlantDecorations */
#define SPELL_DECO_KIND 0x29

#define SPELL_EFFECT_TERRAIN 0x1E
#define SPELL_EFFECT_ORE     0x24
#define SPELL_EFFECT_PLANTS  0x25
#define SPELL_EFFECT_DECO    0x2F
#define SPELL_EFFECT_FISH    0x30
#define SPELL_EFFECT_DARK    0x65 /* with the area effect 0x3B */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the five effects of the fish and ore spells: at the place and at four cells around it, started one after the other */
void PlaceSplashes(int32_t effect, int32_t x, int32_t y)
{
    game::CEffects *effects = game::simulation::CLogic::Current()->effects;
    effects->PlaceResourceEntry(effect, 0, x, y, 0, 0, 0);
    effects->PlaceResourceEntry(effect, 0, x - 2, y + 1, 3, 0, 0);
    effects->PlaceResourceEntry(effect, 0, x - 1, y - 3, 6, 0, 0);
    effects->PlaceResourceEntry(effect, 0, x + 1, y - 1, 10, 0, 0);
    effects->PlaceResourceEntry(effect, 0, x + 3, y + 2, 13, 0, 0);
}

}

int32_t PriestSpellCast::ConvertTerrain()
{
    const int32_t source = ::config::MagicConfigTables::Value(::config::MagicConfigTables::TerrainSources, race);
    int32_t sourceGroup = source & 0xF0;
    if (sourceGroup == 0 || source == ::config::MagicConfigTables::Value(::config::MagicConfigTables::TerrainTargets, race))
        sourceGroup = -1;
    const int32_t radius = tableValue - 2 >= 0 ? tableValue - 2 : 0;
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t result = -1;
    ForEachCell(x, y, static_cast<uint32_t>(radius), [&](int32_t cellX, int32_t cellY, int32_t cell) {
        const engine::CellKind kind = land.KindAt(static_cast<uint32_t>(cell));
        int32_t code;
        int32_t last = tableValue;
        if (kind == engine::CellKind::SnowRocky || kind == engine::CellKind::Snow || kind == engine::CellKind::RockLight) {
            code = 0;
        } else if ((land.CellFlags()[cell] & 4) != 0) {
            code = 4;
            last = 5;
        } else if ((static_cast<int32_t>(kind) & 0xF0) == sourceGroup) {
            code = race + 1;
            if (code == -1)
                return false;
        } else {
            return true;
        }
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_TERRAIN, 0, x, y, 0, 0, 0);
        for (int32_t step = 0; step <= last; ++step)
            SendLogicMessage(4, step + 1, 0, (static_cast<uint32_t>(y) << 16) | static_cast<uint32_t>(x),
                             (static_cast<uint32_t>(code) << 16) | static_cast<uint32_t>(step));
        result = code;
        return false;
    });
    return result;
}

int32_t PriestSpellCast::AddFish()
{
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t added = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t, int32_t, int32_t cell) {
        if (!engine::IsInGroup(land.KindAt(static_cast<uint32_t>(cell)), engine::CellKind::Water0))
            return true;
        const uint8_t level = land.LevelBytes()[cell];
        const int32_t low = level & 0xF;
        if (((level & 0xF0) != 0 && low != 0) || low >= 15) {
            if (added == 0)
                added = 1;
            return true;
        }
        const uint32_t draw = (game::CGameType::Running().NextRandom() >> 16) & 3;
        int32_t raised = low + static_cast<int32_t>((draw >> 1) & 1) + static_cast<int32_t>(draw & 1) + 1;
        if (raised > 15)
            raised = 15;
        land.LevelBytes()[cell] = static_cast<uint8_t>(raised);
        added += raised - low;
        return added < amount;
    });
    if (added > 0)
        PlaceSplashes(SPELL_EFFECT_FISH, x, y);
    return added;
}

int32_t PriestSpellCast::AddOre()
{
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t added = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t, int32_t, int32_t cell) {
        if (!engine::IsInGroup(land.KindAt(static_cast<uint32_t>(cell)), engine::CellKind::Rock))
            return true;
        const uint8_t level = land.LevelBytes()[cell];
        const int32_t low = level & 0xF;
        if (low <= 0 || low >= 15) {
            if (added == 0)
                added = 1;
            return true;
        }
        const int32_t draw = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3);
        int32_t raised = low + draw + (low >> 2) + 1;
        if (raised > 15)
            raised = 15;
        land.LevelBytes()[cell] = static_cast<uint8_t>(raised | (level & 0xF0));
        added += raised - low;
        return added < amount;
    });
    if (added > 0)
        PlaceSplashes(SPELL_EFFECT_ORE, x, y);
    return added;
}

int32_t PriestSpellCast::MarkPlants()
{
    const game::map::Landscape land = game::map::Landscape::Get();

    int32_t marked = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t, int32_t, int32_t cell) {
        const engine::CellKind kind = land.KindAt(static_cast<uint32_t>(cell));
        if (!engine::IsInGroup(kind, engine::CellKind::Desert) && !engine::IsInGroup(kind, engine::CellKind::Grass))
            return true;
        const uint32_t objectId = land.ObjectStore()[cell];
        if (objectId == 0)
            return true;
        void *plant = msvc6::RTDynamicCast(CObjectList::Instance()[objectId], 0, game::RttiTypes::IEntity(),
                                           game::RttiTypes::CPlant(), 0);
        if (plant != nullptr) {
            static_cast<game::simulation::ObjectBase *>(plant)->AddFlag(ObjectFlags::SettlerTask);
            ++marked;
        } else if (marked == 0) {
            marked = 1;
        }
        return true;
    });
    if (marked > 0)
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_PLANTS, 0, x, y, 0, 0, 0);
    return marked;
}

int32_t PriestSpellCast::PlantDecorations()
{
    const game::map::Landscape land = game::map::Landscape::Get();
    const int32_t cells = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(tableValue)) + 1;
    const int8_t *steps = game::CellOffsetTable::Steps();

    int32_t planted = 0;
    for (int32_t tries = 0; tries < cells; ++tries) {
        const uint32_t step = (game::CGameType::Running().NextRandom() >> 16) % static_cast<uint32_t>(cells);
        const int32_t cellX = x + steps[4 * static_cast<int32_t>(step) - 1];
        const int32_t cellY = y + steps[4 * static_cast<int32_t>(step)];
        const uint32_t size = static_cast<uint32_t>(land.Size());
        if (static_cast<uint32_t>(cellX) >= size || static_cast<uint32_t>(cellY) >= size)
            continue;
        const int32_t cell = static_cast<int32_t>(size) * cellY + cellX;
        uint32_t tile = game::movement::CWalkingCatapult::CatapultIndex()[cell];
        if (tile >= 0x8000)
            tile = 0;
        if (game::map::TileRecord::At(tile).Sector() == 0)
            continue;
        const engine::CellKind kind = land.KindAt(static_cast<uint32_t>(cell));
        if (!engine::IsInGroup(kind, engine::CellKind::Grass) && !engine::IsInGroup(kind, engine::CellKind::Desert) &&
            !engine::IsInGroup(kind, engine::CellKind::Mud))
            continue;
        game::simulation::CDecoObjects &decos = game::simulation::CDecoObjects::Instance();
        if (!decos.TestKindCells(cellX, cellY, SPELL_DECO_KIND, 0, 1))
            continue;
        const int32_t stage = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3) + 8;
        if (decos.MarkCell(cellX, cellY, SPELL_DECO_KIND, stage, 1) == 0)
            continue;
        const int32_t variant = static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 3);
        game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_DECO, 0, cellX, cellY, variant, 0, 0);
        tries += static_cast<int32_t>((game::CGameType::Running().NextRandom() >> 16) & 7);
        if (++planted >= amount)
            break;
    }
    return planted;
}

int32_t PriestSpellCast::UpdateDecoArea()
{
    game::simulation::CLogic::Current()->effects->PlaceResourceEntry(SPELL_EFFECT_DARK, 0x3B, x, y, 0, 0, 0);
    int32_t updated = 0;
    ForEachCell(x, y, static_cast<uint32_t>(tableValue), [&](int32_t, int32_t, int32_t cell) {
        game::simulation::CDecoObjects::Instance().UpdateCell(cell, 1);
        ++updated;
        return true;
    });
    return updated;
}

int32_t PriestSpellCast::RevealArea()
{
    const uint32_t until = static_cast<uint32_t>(game::CGameType::Running().tick) + static_cast<uint32_t>(RevealDuration());
    game::map::CFogging::Current()->AddRevealRecord(static_cast<uint32_t>(x), static_cast<uint32_t>(y), until,
                                                    static_cast<uint32_t>(player));
    return 1;
}

}
}
}

/* the hook entries (thiscall, no argument) */
CC_THISCALL int32_t S4R_PriestSpellCast_ConvertTerrain(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->ConvertTerrain();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_AddFish(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->AddFish();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_AddOre(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->AddOre();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_MarkPlants(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->MarkPlants();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_PlantDecorations(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->PlantDecorations();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_UpdateDecoArea(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->UpdateDecoArea();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_PriestSpellCast_RevealArea(game::roles::settlers::PriestSpellCast *self)
{
    const int32_t result = self->RevealArea();
    S4R_NO_TAIL_JUMP();
    return result;
}
