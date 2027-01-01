/**
 * @file CAnimalManager_Load.cpp
 * @brief CAnimalManager::LoadAnimalData (0x416390, the loader called by the original init 0x415340)
 * @details
 *   the animal config: 11 amounts and limits of ANIMAL_DATA (+0x100..+0x118, +0x178, the trees and land population), the map scale (tiling object, /0x6400), the 17 kinds and the 8 effects of their sections (RACE rule table at 0x7D19B4), their fields, and the lists by land type (tables at +0x60 and +0xA4). The config and the tiling object are called through their vtables. Two log calls (0x4F69B0) are the original's. Checked: Romans 1 seed trace identical with and without the hook; the loaded values (kinds, effects, list sizes, amounts: 90 dump lines) are identical with and without it (temporary dump in the teardown, removed).
 */

/*
 * CAnimalManager_Load.cpp - the animal settings of the config: CAnimalManager::LoadAnimalData (0x416390).
 *
 * The config object is the pointer at 0xA32A34 (vtable slot 0x34: GetInt(section, key, default); slot 0x2C:
 * the section exists). The game's tiling object (0x5F916C, vtable slot 0x34) gives the map size: the amounts are
 * multiplied by its value divided by 0x6400 (at least 1). The kinds are the sections of 0x4F31C0 (1..17), the
 * effects those at 0x5C322C (0..7). A kind or effect is loaded when its RACE is -1 or equal to a race of the rule
 * table at 0x7D19B4 (count at 0x7D207C, entries of 0x30 bytes, 1-based). Its LAND_TYPE selects the list the index
 * is appended to (table A for kinds, table B for effects), and the land type gives the range fields.
 */
#include "msvc6.h"
#include "util/Traces.hpp"
#include "game/map/CTiling.hpp"
#include "util/GameHeap.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalKind.hpp"
#include "util/DwordVector.hpp"
#include "config/CConfigManager.hpp"
#include "game/CPlayerManager.hpp"

namespace game {
namespace animals {

#define ANIMAL_SECTION   "ANIMAL_DATA"

/* 0x5C322C of the original */
static constexpr const char *kEffectNames[8] = {
    "EFFECT_BUTTERFLY1", "EFFECT_BUTTERFLY2", "EFFECT_BUTTERFLY3", "EFFECT_BIRD",
    "EFFECT_SEAGULL1", "EFFECT_SEAGULL2", "EFFECT_DUCKMA", "EFFECT_DUCKFE",
};

/* the config object: GetInt(section, key, default) and SectionExists(section, 0) */
static int ConfigInt(const char *section, const char *key, int def)
{
    return config::CConfigManager::Current()->CallGetIntIfPresent(section, key, def);
}

static bool ConfigSectionExists(const char *section)
{
    return config::CConfigManager::Current()->CallHasKey(section, nullptr);
}

/* the key of race rule i (1-based, 0x30 bytes each) */
static int RaceRuleKey(int i)
{
    return ::game::CPlayerManager::Info(i).race;
}

/* a new list: an object of 0x10 bytes with empty first, last and end (NULL when the allocation fails); the first
   four bytes (the allocator of the VC6 vector) are zeroed as the original does */
static util::DwordVector *NewList()
{
    util::DwordVector *list = util::NewBytes<util::DwordVector>(0x10);
    if (list != 0) {
        __builtin_memset(list, 0, 4);
        list->first = 0;
        list->last = 0;
        list->end = 0;
    }
    return list;
}

/* a kind or effect is loaded when its race is -1 or one of the race rules */
static bool RaceAccepted(int race)
{
    if (race <= -1)
        return true;
    for (int i = game::CPlayerManager::NumPlayers(); i >= 1; i--) {
        if (RaceRuleKey(i) == race)
            return true;
    }
    return false;
}

/* the fields of a loaded kind or effect; index is the kind (1..17) or effect (0..7) appended to its list */
static void LoadFields(CAnimalManager *m, AnimalKind *e, int index, const char *name, util::DwordVector **lists,
                       int searchRad)
{
    e->landType = ConfigInt(name, "LAND_TYPE", 0);
    e->huntable = ConfigInt(name, "HUNTABLE", 0) != 0;
    e->runaway = ConfigInt(name, "RUNAWAY", 0) != 0;
    e->speedDivider = ConfigInt(name, "SPEED_DIVIDER", 0);
    int sound = ConfigInt(name, "SOUND", 0);
    e->sound = (sound == -1) ? 0 : sound;
    e->soundInterval = (uint8_t)ConfigInt(name, "SOUND_INTERVAL", 100);
    e->searchRad = searchRad;

    /* the index joins the list of its land type (the land type is not range checked, as in the original) */
    util::DwordVector *list = lists[e->landType];
    uint32_t value = (uint32_t)index;
    list->InsertN(list->last, 1, &value);

    switch (e->landType) {
    case 2:
        e->rangeA = m->plainTrees;
        e->rangeB = m->lightTrees - 1;
        break;
    case 3:
        e->rangeA = m->lightTrees - 1;
        e->rangeB = m->deepTrees - 1;
        break;
    case 4:
        e->rangeA = m->deepTrees;
        e->rangeB = 0xFF;
        break;
    default:
        e->rangeA = 0;
        e->rangeB = 0;
        break;
    }
}

static void ZeroEntry(AnimalKind *e)
{
    __builtin_memset(static_cast<void *>(e), 0, sizeof(*e));
}

/* 0x416390 (fastcall) */
void CAnimalManager::LoadAnimalData()
{
    for (int i = 0; i < 0xB4; i++)
        ((uint32_t *)AnimalKind::Kinds())[i] = 0;
    for (int i = 0; i < 0x50; i++)
        ((uint32_t *)AnimalKind::Effects())[i] = 0;

    maxAnimals = ConfigInt(ANIMAL_SECTION, "MAX_ANIMALS", 1000);
    maxMystic = ConfigInt(ANIMAL_SECTION, "MAX_MYSTIC", 4);
    fishMin = ConfigInt(ANIMAL_SECTION, "FISH_MIN", 2);
    plainTrees = ConfigInt(ANIMAL_SECTION, "PLAIN_TREES", 1);
    lightTrees = ConfigInt(ANIMAL_SECTION, "LIGHT_TREES", 4);
    deepTrees = ConfigInt(ANIMAL_SECTION, "DEEP_TREES", 8);
    landPop = ConfigInt(ANIMAL_SECTION, "LAND_POP", 8);
    amountButterfly = ConfigInt(ANIMAL_SECTION, "AMOUNT_BUTTERFLY", 0);
    amountBirds = ConfigInt(ANIMAL_SECTION, "AMOUNT_BIRDS", 0);
    amountSeagull = ConfigInt(ANIMAL_SECTION, "AMOUNT_SEAGULL", 0);
    amountDuck = ConfigInt(ANIMAL_SECTION, "AMOUNT_DUCK", 0);

    int scale = game::map::CTiling::Current()->LandTotal() / 0x6400;
    if (scale == 0)
        scale = 1;
    amountButterfly *= scale;
    amountBirds *= scale;
    amountSeagull *= scale;

    int searchRad = ConfigInt(ANIMAL_SECTION, "SEARCH_RAD", 10);

    for (int i = 0; i < 17; i++) {
        tableA[i] = NewList();
        tableB[i] = NewList();
    }

    /* the kinds 1..17 */
    for (int k = 1; k < 0x12; k++) {
        const char *name = KindName(k);
        if (!ConfigSectionExists(name)) {
            S4R_Trace(
                "CAnimalMgr::LoadAnimalData : No config data for animal %s available", name); /* "CAnimalMgr::LoadAnimalData : No config data for animal %s available" */
            continue;
        }
        AnimalKind *e = &AnimalKind::Kinds()[k];
        ZeroEntry(e);
        e->race = ConfigInt(name, "RACE", -1);
        if (!RaceAccepted(e->race))
            continue;
        LoadFields(this, e, k, name, tableA, searchRad);
    }

    /* the effects 0..7 */
    for (int k = 0; k < 8; k++) {
        const char *name = kEffectNames[k];
        if (!ConfigSectionExists(name)) {
            S4R_Trace(
                "CAnimalMgr::LoadAnimalData : No config data for animal effect %s available", name); /* "... No config data for animal effect %s available" */
            continue;
        }
        AnimalKind *e = &AnimalKind::Effects()[k];
        ZeroEntry(e);
        e->race = ConfigInt(name, "RACE", -1);
        if (!RaceAccepted(e->race))
            continue;
        LoadFields(this, e, k, name, tableB, searchRad);
    }
}

}
}

/* the fastcall hook entry of 0x416390 */
void CC_FASTCALL S4R_CAnimalManager_LoadAnimalData(game::animals::CAnimalManager *self)
{
    self->LoadAnimalData();
}
