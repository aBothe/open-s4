/* game/names/CNameValueMap.cpp - CNameValueMap::Build (0x48FF30): the table of the game's enumeration names.
 *
 * The original is a constructor of the name table: it builds the tree (0x496410), the raw 0xC object (0x495E60, vptr
 * 0x5D6AD8, owner at +8), then one insert per row of kRows in table order. Its copies of each row's pair only share string
 * buffers, so this code makes one key per row. A name that is already in the map keeps its first value, as there. */
#include "game/names/CNameValueMap.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"

namespace game::names {

namespace {

/* 0x495E60: thiscall on the raw object, one argument (1), ret 4 */
typedef void (CC_THISCALL *RawObjectConstructFn)(void *object, int32_t argument);

/* the virtual table of the raw 0xC object (its class is not known) */
const uint32_t kRawObjectVtable = 0x005D6AD8u;
/* the raw object keeps its owner at +8 */
const uint32_t kRawObjectOwnerOffset = 8;

} // namespace

const CNameValueMap::Row CNameValueMap::kRows[] = {
    { "RACE_ROMAN", 0 }, /* 0x0049000c */
    { "RACE_VIKING", 1 }, /* 0x004900cc */
    { "RACE_MAYA", 2 }, /* 0x0049018d */
    { "RACE_DARK", 3 }, /* 0x0049024a */
    { "RACE_TROJAN", 4 }, /* 0x0049030b */
    { "PERMANENT", 0 }, /* 0x004903cc */
    { "TIMED", 1 }, /* 0x0049048d */
    { "EVENT", 2 }, /* 0x0049054a */
    { "TRIGGER_MILLER_WORK", 3 }, /* 0x00490607 */
    { "TRIGGER_BAKER_WORK", 4 }, /* 0x004906c8 */
    { "TRIGGER_BAKER_SMALLSMOKE", 5 }, /* 0x00490789 */
    { "TRIGGER_COALMINE_PUSHOUT", 1 }, /* 0x0049084a */
    { "TRIGGER_COALMINE_PUSHIN", 2 }, /* 0x00490907 */
    { "TRIGGER_SMELTGOLD_MELTED", 6 }, /* 0x004909c8 */
    { "TRIGGER_SMELTGOLD_SMOKE", 7 }, /* 0x00490a89 */
    { "TRIGGER_SMELTIRON_MELTED", 8 }, /* 0x00490b4a */
    { "TRIGGER_SMELTIRON_SMOKE", 9 }, /* 0x00490c0b */
    { "TRIGGER_TOOLSMITH_SMOKE", 10 }, /* 0x00490ccc */
    { "TRIGGER_TOOLSMITH_SMALLSMOKE", 11 }, /* 0x00490d8d */
    { "TRIGGER_WEAPONSMITH_SMOKE", 12 }, /* 0x00490e4e */
    { "TRIGGER_WEAPONSMITH_SMALLSMOKE", 13 }, /* 0x00490f0f */
    { "TRIGGER_SMALLTOWER_DAMAGE_SMOKE", 14 }, /* 0x00490fd0 */
    { "TRIGGER_BIGTOWER_DAMAGE_SMOKE", 15 }, /* 0x00491091 */
    { "TRIGGER_LOOKOUT", 16 }, /* 0x00491152 */
    { "TRIGGER_START_SLOT0", 17 }, /* 0x00491213 */
    { "TRIGGER_START_SLOT1", 18 }, /* 0x004912d4 */
    { "TRIGGER_START_SLOT2", 19 }, /* 0x00491395 */
    { "TRIGGER_START_SLOT3", 20 }, /* 0x00491456 */
    { "TRIGGER_START_SLOT4", 21 }, /* 0x00491517 */
    { "TRIGGER_START_SLOT5", 22 }, /* 0x004915d8 */
    { "TRIGGER_START_SLOT6", 23 }, /* 0x00491699 */
    { "TRIGGER_START_SLOT7", 24 }, /* 0x0049175a */
    { "TRIGGER_START_SLOT8", 25 }, /* 0x0049181b */
    { "TRIGGER_START_SLOT9", 26 }, /* 0x004918dc */
    { "TRIGGER_STOP_SLOT0", 27 }, /* 0x0049199d */
    { "TRIGGER_STOP_SLOT1", 28 }, /* 0x00491a5e */
    { "TRIGGER_STOP_SLOT2", 29 }, /* 0x00491b1f */
    { "TRIGGER_STOP_SLOT3", 30 }, /* 0x00491be0 */
    { "TRIGGER_STOP_SLOT4", 31 }, /* 0x00491c91 */
    { "TRIGGER_STOP_SLOT5", 32 }, /* 0x00491d0c */
    { "TRIGGER_STOP_SLOT6", 33 }, /* 0x00491d87 */
    { "TRIGGER_STOP_SLOT7", 34 }, /* 0x00491e02 */
    { "TRIGGER_STOP_SLOT8", 35 }, /* 0x00491e7d */
    { "TRIGGER_STOP_SLOT9", 36 }, /* 0x00491ef8 */
    { "TRIGGER_CLEAR_SLOT0", 37 }, /* 0x00491f73 */
    { "TRIGGER_CLEAR_SLOT1", 38 }, /* 0x00491fee */
    { "TRIGGER_CLEAR_SLOT2", 39 }, /* 0x00492069 */
    { "TRIGGER_CLEAR_SLOT3", 40 }, /* 0x004920e4 */
    { "TRIGGER_CLEAR_SLOT4", 41 }, /* 0x0049215f */
    { "TRIGGER_CLEAR_SLOT5", 42 }, /* 0x004921da */
    { "TRIGGER_CLEAR_SLOT6", 43 }, /* 0x00492255 */
    { "TRIGGER_CLEAR_SLOT7", 44 }, /* 0x004922d0 */
    { "TRIGGER_CLEAR_SLOT8", 45 }, /* 0x0049234b */
    { "TRIGGER_CLEAR_SLOT9", 46 }, /* 0x004923c6 */
    { "HOUSE_KIND_BUILDINGSITE", 0 }, /* 0x00492441 */
    { "HOUSE_KIND_SIMPLE", 1 }, /* 0x004924bc */
    { "HOUSE_KIND_PRODUCTION", 4 }, /* 0x00492537 */
    { "HOUSE_KIND_WORKSHOP", 5 }, /* 0x004925b2 */
    { "HOUSE_KIND_MILITARY", 10 }, /* 0x0049262d */
    { "HOUSE_KIND_BARRACK", 11 }, /* 0x004926a8 */
    { "HOUSE_KIND_STORAGE", 12 }, /* 0x00492723 */
    { "HOUSE_KIND_GATHER", 6 }, /* 0x0049279e */
    { "HOUSE_KIND_TRADE", 13 }, /* 0x00492819 */
    { "HOUSE_KIND_RESIDENCE", 14 }, /* 0x00492894 */
    { "HOUSE_KIND_MINE", 7 }, /* 0x00492910 */
    { "HOUSE_KIND_WORKUP", 2 }, /* 0x00492987 */
    { "HOUSE_KIND_ANIMALRANCH", 3 }, /* 0x004929fe */
    { "HOUSE_KIND_FARM", 8 }, /* 0x00492a79 */
    { "HOUSE_KIND_LOOKOUTTOWER", 9 }, /* 0x00492af4 */
    { "HOUSE_KIND_CASTLE", 15 }, /* 0x00492b6f */
    { "HOUSE_KIND_SMALLTEMPLE", 16 }, /* 0x00492bea */
    { "HOUSE_KIND_BIGTEMPLE", 17 }, /* 0x00492c65 */
    { "HOUSE_KIND_DARKTEMPLE", 18 }, /* 0x00492ce0 */
    { "HOUSE_KIND_EYECATCHER", 19 }, /* 0x00492d5b */
    { "HOUSE_KIND_MUSHROOMFARM", 20 }, /* 0x00492dd6 */
    { "HOUSE_KIND_MANAKOPTERHALL", 21 }, /* 0x00492e51 */
    { "SEARCH_NO_SEARCH", 0 }, /* 0x00492ecc */
    { "SEARCH_FISH", 1 }, /* 0x00492f47 */
    { "SEARCH_GRAIN_SEED_POS", 2 }, /* 0x00492fbe */
    { "SEARCH_GRAIN", 3 }, /* 0x00493035 */
    { "SEARCH_AGAVE_SEED_POS", 4 }, /* 0x004930b0 */
    { "SEARCH_AGAVE", 5 }, /* 0x0049312b */
    { "SEARCH_SUNFLOWER_SEED_POS", 25 }, /* 0x004931a6 */
    { "SEARCH_SUNFLOWER", 26 }, /* 0x00493221 */
    { "SEARCH_TREE_SEED_POS", 6 }, /* 0x0049329c */
    { "SEARCH_TREE_SEED_POS_MAYA", 7 }, /* 0x00493313 */
    { "SEARCH_TREE", 8 }, /* 0x0049338e */
    { "SEARCH_VINE_SEED_POS", 9 }, /* 0x00493409 */
    { "SEARCH_VINE", 10 }, /* 0x00493484 */
    { "SEARCH_BEEHIVE_SEED_POS", 11 }, /* 0x004934ff */
    { "SEARCH_BEEHIVE", 12 }, /* 0x0049357a */
    { "SEARCH_MUSHROOM_SEED_POS", 13 }, /* 0x004935f5 */
    { "SEARCH_MUSHROOM", 14 }, /* 0x00493670 */
    { "SEARCH_STONE", 15 }, /* 0x004936eb */
    { "SEARCH_VENISON", 16 }, /* 0x00493766 */
    { "SEARCH_WATER", 17 }, /* 0x004937e1 */
    { "SEARCH_GOLD", 18 }, /* 0x0049385c */
    { "SEARCH_IRON", 19 }, /* 0x004938d7 */
    { "SEARCH_COAL", 20 }, /* 0x00493952 */
    { "SEARCH_GRANITE", 21 }, /* 0x004939cd */
    { "SEARCH_SULFUR", 22 }, /* 0x00493a48 */
    { "SEARCH_DARK_LAND", 23 }, /* 0x00493ac3 */
    { "SEARCH_GREEN_LAND", 24 }, /* 0x00493b3e */
    { "CDecoObjMgr::VINE", 0 }, /* 0x00493bb9 */
    { "CDecoObjMgr::AGAVE", 1 }, /* 0x00493c34 */
    { "CDecoObjMgr::TREE", 2 }, /* 0x00493cab */
    { "CDecoObjMgr::GRAIN", 3 }, /* 0x00493d22 */
    { "CDecoObjMgr::HIVE", 6 }, /* 0x00493d9d */
    { "CDecoObjMgr::MUSHROOM", 4 }, /* 0x00493e18 */
    { "CDecoObjMgr::SUNFLOWER", 7 }, /* 0x00493e8f */
    { "CARRIER_ROLE", 1 }, /* 0x00493f0a */
    { "DIGGER_ROLE", 2 }, /* 0x00493f81 */
    { "BUILDER_ROLE", 3 }, /* 0x00493ff8 */
    { "HOUSE_WORKER_ROLE", 4 }, /* 0x00494073 */
    { "FREE_WORKER_ROLE", 5 }, /* 0x004940ee */
    { "PLANTER_ROLE", 6 }, /* 0x00494169 */
    { "SOLDIER_ROLE", 7 }, /* 0x004941e0 */
    { "HUNTER_ROLE", 8 }, /* 0x0049425b */
    { "PRIEST_ROLE", 9 }, /* 0x004942d6 */
    { "SABOTEUR_ROLE", 10 }, /* 0x00494351 */
    { "PIONEER_ROLE", 11 }, /* 0x004943cc */
    { "GEOLOGIST_ROLE", 12 }, /* 0x00494447 */
    { "GARDENER_ROLE", 13 }, /* 0x004944c2 */
    { "DARK_GARDENER_ROLE", 14 }, /* 0x0049453d */
    { "MUSHROOMFARMER_ROLE", 15 }, /* 0x004945b8 */
    { "SHAMAN_ROLE", 16 }, /* 0x00494633 */
    { "SLAVE_ROLE", 17 }, /* 0x004946ae */
    { "FLEE_ROLE", 18 }, /* 0x0049472f */
    { "THIEF_ROLE", 19 }, /* 0x004947b0 */
    { "DONKEY_ROLE", 20 }, /* 0x00494831 */
    { "DOOR_ROLE", 21 }, /* 0x004948b2 */
    { "TOWER_SOLDIER_ROLE", 22 }, /* 0x00494933 */
    { "SQUAD_LEADER_ROLE", 23 }, /* 0x004949b4 */
    { "HJB_ROLE", 24 }, /* 0x00494a35 */
    { "CEntityTask::GO_VIRTUAL", 0 }, /* 0x00494ab6 */
    { "CEntityTask::WORK_VIRTUAL", 1 }, /* 0x00494b37 */
    { "CEntityTask::WAIT_VIRTUAL", 2 }, /* 0x00494bb4 */
    { "CEntityTask::PRODUCE_VIRTUAL", 3 }, /* 0x00494c31 */
    { "CEntityTask::PUT_GOOD_VIRTUAL", 4 }, /* 0x00494cb2 */
    { "CEntityTask::GET_GOOD_VIRTUAL", 5 }, /* 0x00494d33 */
    { "CEntityTask::GO", 6 }, /* 0x00494db4 */
    { "CEntityTask::GO_TO_POS", 7 }, /* 0x00494e31 */
    { "CEntityTask::GO_TO_POS_ROUGHLY", 33 }, /* 0x00494eb2 */
    { "CEntityTask::GO_TO_DESTINATION", 8 }, /* 0x00494f33 */
    { "CEntityTask::GUARD_DESTINATION", 9 }, /* 0x00494fb4 */
    { "CEntityTask::GO_TO_TARGET", 10 }, /* 0x00495035 */
    { "CEntityTask::ENTER_TARGET", 11 }, /* 0x004950b6 */
    { "CEntityTask::ATTACK_TARGET", 12 }, /* 0x00495137 */
    { "CEntityTask::RESOURCE_GATHERING", 13 }, /* 0x004951b8 */
    { "CEntityTask::GO_HOME", 14 }, /* 0x00495239 */
    { "CEntityTask::GO_TARGET_OFFSET", 15 }, /* 0x004952ba */
    { "CEntityTask::WORK", 16 }, /* 0x0049533b */
    { "CEntityTask::WAIT", 17 }, /* 0x004953bc */
    { "CEntityTask::GO_TO_SOURCE_PILE", 18 }, /* 0x0049543d */
    { "CEntityTask::GO_TO_DESTINATION_PILE", 19 }, /* 0x004954be */
    { "CEntityTask::GET_GOOD_CHANGE_JOB", 20 }, /* 0x0049553f */
    { "CEntityTask::PUT_GOOD", 21 }, /* 0x004955c0 */
    { "CEntityTask::GET_GOOD", 22 }, /* 0x00495641 */
    { "CEntityTask::LOAD_GOOD", 23 }, /* 0x004956c2 */
    { "CEntityTask::CHECKIN", 24 }, /* 0x00495743 */
    { "CEntityTask::PLANT", 25 }, /* 0x004957c4 */
    { "CEntityTask::CHANGE_JOB", 26 }, /* 0x00495845 */
    { "CEntityTask::IDLE", 27 }, /* 0x004958c6 */
    { "CEntityTask::WORK_ON_ENTITY", 28 }, /* 0x00495947 */
    { "CEntityTask::WORK_ON_ENTITY_VIRTUAL", 29 }, /* 0x004959c8 */
    { "CEntityTask::RESOURCE_GATHERING_VIRTUAL", 30 }, /* 0x00495a49 */
    { "CEntityTask::SEARCH", 31 }, /* 0x00495aca */
    { "CEntityTask::ATTACK_REACTION", 32 }, /* 0x00495b4b */
    { "CEntityTask::HEAL_ENTITY", 34 }, /* 0x00495bcc */
    { "CEntityTask::HEAL_ENTITY_VIRTUAL", 35 }, /* 0x00495c4d */
    { "CEntityTask::GO_TO_TARGET_ROUGHLY", 37 }, /* 0x00495cce */
    { "CEntityTask::CHANGE_TYPE_AT_BARRACKS", 38 }, /* 0x00495d4f */
    { "CEntityTask::CHANGE_JOB_COME_TO_WORK", 39 }, /* 0x00495dd0 */
};
static_assert(sizeof(CNameValueMap::kRows) / sizeof(CNameValueMap::kRows[0]) == 173, "173 rows, as the original inserts");

/* 0x48FF30 (thiscall, no arguments, plain ret; eax = this) */
CNameValueMap *CNameValueMap::Build()
{
    map.compare = 0; /* the empty comparator and allocator objects */
    map.alloc = 0;
    map.multi = 0;
    msvc6::NameMap::Init(map);

    /* the raw object: new(0xC), 0x495E60(object, 1), vptr 0x5D6AD8, owner at +8. If a throw comes later, the original frees
     * the raw memory (its unwind state 1), so the guard does the same until the function returns */
    void *object = msvc6::OperatorNew(0xC);
    msvc6::UnwindGuard freeObject([&] {
        if (object != nullptr)
            msvc6::OperatorDelete(object);
    });
    if (object != nullptr) {
        reinterpret_cast<RawObjectConstructFn>(uintptr_t(0x00495E60u))(object, 1);
        *reinterpret_cast<CNameValueMap **>(static_cast<uint8_t *>(object) + kRawObjectOwnerOffset) = this;
        *reinterpret_cast<uint32_t *>(object) = kRawObjectVtable;
    }

    for (const Row &row : kRows) {
        msvc6::MsvcString name;
        name.Init(row.name);
        msvc6::UnwindGuard releaseName([&name] { name.Free(); });
        bool inserted;
        msvc6::NameMap::Insert(map, {name, row.value}, inserted);
    }
    freeObject.Dismiss();
    return this;
}

} // namespace game::names

/* the hook thunk: the original's convention (this in ecx, no arguments, ret 0) */
namespace game::names {

CNameValueMap *CC_THISCALL S4R_CNameValueMap_Build(CNameValueMap *self)
{
    CNameValueMap *result = self->Build();
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace game::names
