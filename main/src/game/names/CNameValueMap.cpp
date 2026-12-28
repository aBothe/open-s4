/* game/names/CNameValueMap.cpp - CNameValueMap::Build, the original 0x48FF30 (thiscall, no arguments, plain ret; eax = this).
 *
 * The original is a constructor of the name table: it builds the tree, the raw 0xC object (0x495E60, vptr 0x5D6AD8, owner at
 * +8), then one insert per row of kRows in table order. Each row's pair is (name, value) of that row only: the copies through
 * the second pair (0x496080, 0x497240) and the copies around the insert (0x5C1594, 0x5C13B0) carry the row's own name and
 * value. The original's 350 unwind states are reduced to the objects alive in a row (see the guards below).
 *
 * The compare and allocator arguments of the tree constructor are empty classes: the original copies an uninitialised byte
 * that nothing reads, so this code passes zeroed bytes.
 */
#include "game/names/CNameValueMap.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "UnwindGuard.hpp"

namespace game::names {

namespace {

/* ---- the original helpers, called by address ---- */
/* 0x4970F0: cdecl, three stack arguments (out, name, &value), plain ret; builds the pair in out and returns out */
typedef NameValuePair *(CC_CDECL *PairMakeFn)(NameValuePair *out, const msvc6::MsvcString *name, const int32_t *value);
/* 0x496080: thiscall, one argument (the source pair), ret 4; copy-constructs self, returns self */
typedef NameValuePair *(CC_THISCALL *PairCopyFn)(NameValuePair *self, const NameValuePair *source);
/* 0x496040 and 0x4961E0 (the same code): thiscall, no arguments, plain ret; releases the string of the pair */
typedef void (CC_THISCALL *PairReleaseFn)(NameValuePair *self);
/* 0x497240: thiscall, one argument (the source pair), ret 4; assigns the source to self, returns self */
typedef NameValuePair *(CC_THISCALL *PairAssignFn)(NameValuePair *self, const NameValuePair *source);
/* 0x4962D0 (DirectKey rows) and 0x496450 (CopiedKey rows): thiscall on the map, two arguments (the result slot, the key
 * pair), ret 8; inserts the pair and writes pair<iterator, bool> to the result slot */
typedef void (CC_THISCALL *MapInsertFn)(CNameValueMap *map, NameValueInsertResult *result, const NameValuePair *key);
/* 0x4966A0: thiscall (ecx = destination), two arguments (source result, &source.inserted), ret 8; copies the result */
typedef void (CC_THISCALL *InsertResultCopyFn)(NameValueInsertResult *destination, const NameValueInsertResult *source,
                                               const uint8_t *inserted);
/* 0x496410: the _Tree constructor, thiscall on the map, three arguments (compare, multi, allocator), ret 0xC */
typedef void (CC_THISCALL *TreeConstructFn)(CNameValueMap *map, const uint8_t *compare, uint8_t multi, const uint8_t *allocator);
/* 0x495E60: thiscall on the raw object, one argument (1), ret 4 */
typedef void (CC_THISCALL *RawObjectConstructFn)(void *object, int32_t argument);
/* 0x5B0242: operator new(size), cdecl; 0x5AFEF6: operator delete(memory), cdecl */
typedef void *(CC_CDECL *OperatorNewFn)(uint32_t size);
typedef void (CC_CDECL *OperatorDeleteFn)(void *memory);
/* IAT 0x5C13C0 (operator=(const char *)) and 0x5C1510 (assign(const char *)): thiscall, one argument, ret 4 */
typedef msvc6::MsvcString *(CC_THISCALL *StringAssignCStrFn)(msvc6::MsvcString *self, const char *text);

/* the virtual table of the raw 0xC object (its class is not known) */
const uint32_t kRawObjectVtable = EXE_ADDRESS(0x005D6AD8);
/* the raw object keeps its owner at +8 */
const uint32_t kRawObjectOwnerOffset = 8;

uint32_t CStringLength(const char *text)
{
    uint32_t length = 0;
    while (text[length] != '\0')
        ++length;
    return length;
}

} // namespace

const CNameValueMap::Row CNameValueMap::kRows[] = {
    { "RACE_ROMAN", 0, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049000c */
    { "RACE_VIKING", 1, RowForm::CopiedKey, NameAssign::Length }, /* 0x004900cc */
    { "RACE_MAYA", 2, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049018d */
    { "RACE_DARK", 3, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049024a */
    { "RACE_TROJAN", 4, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049030b */
    { "PERMANENT", 0, RowForm::CopiedKey, NameAssign::Length }, /* 0x004903cc */
    { "TIMED", 1, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049048d */
    { "EVENT", 2, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049054a */
    { "TRIGGER_MILLER_WORK", 3, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490607 */
    { "TRIGGER_BAKER_WORK", 4, RowForm::CopiedKey, NameAssign::Length }, /* 0x004906c8 */
    { "TRIGGER_BAKER_SMALLSMOKE", 5, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490789 */
    { "TRIGGER_COALMINE_PUSHOUT", 1, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049084a */
    { "TRIGGER_COALMINE_PUSHIN", 2, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490907 */
    { "TRIGGER_SMELTGOLD_MELTED", 6, RowForm::CopiedKey, NameAssign::Length }, /* 0x004909c8 */
    { "TRIGGER_SMELTGOLD_SMOKE", 7, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490a89 */
    { "TRIGGER_SMELTIRON_MELTED", 8, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490b4a */
    { "TRIGGER_SMELTIRON_SMOKE", 9, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490c0b */
    { "TRIGGER_TOOLSMITH_SMOKE", 10, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490ccc */
    { "TRIGGER_TOOLSMITH_SMALLSMOKE", 11, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490d8d */
    { "TRIGGER_WEAPONSMITH_SMOKE", 12, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490e4e */
    { "TRIGGER_WEAPONSMITH_SMALLSMOKE", 13, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490f0f */
    { "TRIGGER_SMALLTOWER_DAMAGE_SMOKE", 14, RowForm::CopiedKey, NameAssign::Length }, /* 0x00490fd0 */
    { "TRIGGER_BIGTOWER_DAMAGE_SMOKE", 15, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491091 */
    { "TRIGGER_LOOKOUT", 16, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491152 */
    { "TRIGGER_START_SLOT0", 17, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491213 */
    { "TRIGGER_START_SLOT1", 18, RowForm::CopiedKey, NameAssign::Length }, /* 0x004912d4 */
    { "TRIGGER_START_SLOT2", 19, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491395 */
    { "TRIGGER_START_SLOT3", 20, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491456 */
    { "TRIGGER_START_SLOT4", 21, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491517 */
    { "TRIGGER_START_SLOT5", 22, RowForm::CopiedKey, NameAssign::Length }, /* 0x004915d8 */
    { "TRIGGER_START_SLOT6", 23, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491699 */
    { "TRIGGER_START_SLOT7", 24, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049175a */
    { "TRIGGER_START_SLOT8", 25, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049181b */
    { "TRIGGER_START_SLOT9", 26, RowForm::CopiedKey, NameAssign::Length }, /* 0x004918dc */
    { "TRIGGER_STOP_SLOT0", 27, RowForm::CopiedKey, NameAssign::Length }, /* 0x0049199d */
    { "TRIGGER_STOP_SLOT1", 28, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491a5e */
    { "TRIGGER_STOP_SLOT2", 29, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491b1f */
    { "TRIGGER_STOP_SLOT3", 30, RowForm::CopiedKey, NameAssign::Length }, /* 0x00491be0 */
    { "TRIGGER_STOP_SLOT4", 31, RowForm::DirectKey, NameAssign::AssignCString }, /* 0x00491c91 */
    { "TRIGGER_STOP_SLOT5", 32, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491d0c */
    { "TRIGGER_STOP_SLOT6", 33, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491d87 */
    { "TRIGGER_STOP_SLOT7", 34, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491e02 */
    { "TRIGGER_STOP_SLOT8", 35, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491e7d */
    { "TRIGGER_STOP_SLOT9", 36, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491ef8 */
    { "TRIGGER_CLEAR_SLOT0", 37, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491f73 */
    { "TRIGGER_CLEAR_SLOT1", 38, RowForm::DirectKey, NameAssign::Operator }, /* 0x00491fee */
    { "TRIGGER_CLEAR_SLOT2", 39, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492069 */
    { "TRIGGER_CLEAR_SLOT3", 40, RowForm::DirectKey, NameAssign::Operator }, /* 0x004920e4 */
    { "TRIGGER_CLEAR_SLOT4", 41, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049215f */
    { "TRIGGER_CLEAR_SLOT5", 42, RowForm::DirectKey, NameAssign::Operator }, /* 0x004921da */
    { "TRIGGER_CLEAR_SLOT6", 43, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492255 */
    { "TRIGGER_CLEAR_SLOT7", 44, RowForm::DirectKey, NameAssign::Operator }, /* 0x004922d0 */
    { "TRIGGER_CLEAR_SLOT8", 45, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049234b */
    { "TRIGGER_CLEAR_SLOT9", 46, RowForm::DirectKey, NameAssign::Operator }, /* 0x004923c6 */
    { "HOUSE_KIND_BUILDINGSITE", 0, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492441 */
    { "HOUSE_KIND_SIMPLE", 1, RowForm::DirectKey, NameAssign::Operator }, /* 0x004924bc */
    { "HOUSE_KIND_PRODUCTION", 4, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492537 */
    { "HOUSE_KIND_WORKSHOP", 5, RowForm::DirectKey, NameAssign::Operator }, /* 0x004925b2 */
    { "HOUSE_KIND_MILITARY", 10, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049262d */
    { "HOUSE_KIND_BARRACK", 11, RowForm::DirectKey, NameAssign::Operator }, /* 0x004926a8 */
    { "HOUSE_KIND_STORAGE", 12, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492723 */
    { "HOUSE_KIND_GATHER", 6, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049279e */
    { "HOUSE_KIND_TRADE", 13, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492819 */
    { "HOUSE_KIND_RESIDENCE", 14, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492894 */
    { "HOUSE_KIND_MINE", 7, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492910 */
    { "HOUSE_KIND_WORKUP", 2, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492987 */
    { "HOUSE_KIND_ANIMALRANCH", 3, RowForm::DirectKey, NameAssign::Operator }, /* 0x004929fe */
    { "HOUSE_KIND_FARM", 8, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492a79 */
    { "HOUSE_KIND_LOOKOUTTOWER", 9, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492af4 */
    { "HOUSE_KIND_CASTLE", 15, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492b6f */
    { "HOUSE_KIND_SMALLTEMPLE", 16, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492bea */
    { "HOUSE_KIND_BIGTEMPLE", 17, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492c65 */
    { "HOUSE_KIND_DARKTEMPLE", 18, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492ce0 */
    { "HOUSE_KIND_EYECATCHER", 19, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492d5b */
    { "HOUSE_KIND_MUSHROOMFARM", 20, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492dd6 */
    { "HOUSE_KIND_MANAKOPTERHALL", 21, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492e51 */
    { "SEARCH_NO_SEARCH", 0, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492ecc */
    { "SEARCH_FISH", 1, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492f47 */
    { "SEARCH_GRAIN_SEED_POS", 2, RowForm::DirectKey, NameAssign::Operator }, /* 0x00492fbe */
    { "SEARCH_GRAIN", 3, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493035 */
    { "SEARCH_AGAVE_SEED_POS", 4, RowForm::DirectKey, NameAssign::Operator }, /* 0x004930b0 */
    { "SEARCH_AGAVE", 5, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049312b */
    { "SEARCH_SUNFLOWER_SEED_POS", 25, RowForm::DirectKey, NameAssign::Operator }, /* 0x004931a6 */
    { "SEARCH_SUNFLOWER", 26, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493221 */
    { "SEARCH_TREE_SEED_POS", 6, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049329c */
    { "SEARCH_TREE_SEED_POS_MAYA", 7, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493313 */
    { "SEARCH_TREE", 8, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049338e */
    { "SEARCH_VINE_SEED_POS", 9, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493409 */
    { "SEARCH_VINE", 10, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493484 */
    { "SEARCH_BEEHIVE_SEED_POS", 11, RowForm::DirectKey, NameAssign::Operator }, /* 0x004934ff */
    { "SEARCH_BEEHIVE", 12, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049357a */
    { "SEARCH_MUSHROOM_SEED_POS", 13, RowForm::DirectKey, NameAssign::Operator }, /* 0x004935f5 */
    { "SEARCH_MUSHROOM", 14, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493670 */
    { "SEARCH_STONE", 15, RowForm::DirectKey, NameAssign::Operator }, /* 0x004936eb */
    { "SEARCH_VENISON", 16, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493766 */
    { "SEARCH_WATER", 17, RowForm::DirectKey, NameAssign::Operator }, /* 0x004937e1 */
    { "SEARCH_GOLD", 18, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049385c */
    { "SEARCH_IRON", 19, RowForm::DirectKey, NameAssign::Operator }, /* 0x004938d7 */
    { "SEARCH_COAL", 20, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493952 */
    { "SEARCH_GRANITE", 21, RowForm::DirectKey, NameAssign::Operator }, /* 0x004939cd */
    { "SEARCH_SULFUR", 22, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493a48 */
    { "SEARCH_DARK_LAND", 23, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493ac3 */
    { "SEARCH_GREEN_LAND", 24, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493b3e */
    { "CDecoObjMgr::VINE", 0, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493bb9 */
    { "CDecoObjMgr::AGAVE", 1, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493c34 */
    { "CDecoObjMgr::TREE", 2, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493cab */
    { "CDecoObjMgr::GRAIN", 3, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493d22 */
    { "CDecoObjMgr::HIVE", 6, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493d9d */
    { "CDecoObjMgr::MUSHROOM", 4, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493e18 */
    { "CDecoObjMgr::SUNFLOWER", 7, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493e8f */
    { "CARRIER_ROLE", 1, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493f0a */
    { "DIGGER_ROLE", 2, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493f81 */
    { "BUILDER_ROLE", 3, RowForm::DirectKey, NameAssign::Operator }, /* 0x00493ff8 */
    { "HOUSE_WORKER_ROLE", 4, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494073 */
    { "FREE_WORKER_ROLE", 5, RowForm::DirectKey, NameAssign::Operator }, /* 0x004940ee */
    { "PLANTER_ROLE", 6, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494169 */
    { "SOLDIER_ROLE", 7, RowForm::DirectKey, NameAssign::Operator }, /* 0x004941e0 */
    { "HUNTER_ROLE", 8, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049425b */
    { "PRIEST_ROLE", 9, RowForm::DirectKey, NameAssign::Operator }, /* 0x004942d6 */
    { "SABOTEUR_ROLE", 10, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494351 */
    { "PIONEER_ROLE", 11, RowForm::DirectKey, NameAssign::Operator }, /* 0x004943cc */
    { "GEOLOGIST_ROLE", 12, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494447 */
    { "GARDENER_ROLE", 13, RowForm::DirectKey, NameAssign::Operator }, /* 0x004944c2 */
    { "DARK_GARDENER_ROLE", 14, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049453d */
    { "MUSHROOMFARMER_ROLE", 15, RowForm::DirectKey, NameAssign::Operator }, /* 0x004945b8 */
    { "SHAMAN_ROLE", 16, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494633 */
    { "SLAVE_ROLE", 17, RowForm::DirectKey, NameAssign::Operator }, /* 0x004946ae */
    { "FLEE_ROLE", 18, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049472f */
    { "THIEF_ROLE", 19, RowForm::DirectKey, NameAssign::Operator }, /* 0x004947b0 */
    { "DONKEY_ROLE", 20, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494831 */
    { "DOOR_ROLE", 21, RowForm::DirectKey, NameAssign::Operator }, /* 0x004948b2 */
    { "TOWER_SOLDIER_ROLE", 22, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494933 */
    { "SQUAD_LEADER_ROLE", 23, RowForm::DirectKey, NameAssign::Operator }, /* 0x004949b4 */
    { "HJB_ROLE", 24, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494a35 */
    { "CEntityTask::GO_VIRTUAL", 0, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494ab6 */
    { "CEntityTask::WORK_VIRTUAL", 1, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494b37 */
    { "CEntityTask::WAIT_VIRTUAL", 2, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494bb4 */
    { "CEntityTask::PRODUCE_VIRTUAL", 3, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494c31 */
    { "CEntityTask::PUT_GOOD_VIRTUAL", 4, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494cb2 */
    { "CEntityTask::GET_GOOD_VIRTUAL", 5, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494d33 */
    { "CEntityTask::GO", 6, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494db4 */
    { "CEntityTask::GO_TO_POS", 7, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494e31 */
    { "CEntityTask::GO_TO_POS_ROUGHLY", 33, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494eb2 */
    { "CEntityTask::GO_TO_DESTINATION", 8, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494f33 */
    { "CEntityTask::GUARD_DESTINATION", 9, RowForm::DirectKey, NameAssign::Operator }, /* 0x00494fb4 */
    { "CEntityTask::GO_TO_TARGET", 10, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495035 */
    { "CEntityTask::ENTER_TARGET", 11, RowForm::DirectKey, NameAssign::Operator }, /* 0x004950b6 */
    { "CEntityTask::ATTACK_TARGET", 12, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495137 */
    { "CEntityTask::RESOURCE_GATHERING", 13, RowForm::DirectKey, NameAssign::Operator }, /* 0x004951b8 */
    { "CEntityTask::GO_HOME", 14, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495239 */
    { "CEntityTask::GO_TARGET_OFFSET", 15, RowForm::DirectKey, NameAssign::Operator }, /* 0x004952ba */
    { "CEntityTask::WORK", 16, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049533b */
    { "CEntityTask::WAIT", 17, RowForm::DirectKey, NameAssign::Operator }, /* 0x004953bc */
    { "CEntityTask::GO_TO_SOURCE_PILE", 18, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049543d */
    { "CEntityTask::GO_TO_DESTINATION_PILE", 19, RowForm::DirectKey, NameAssign::Operator }, /* 0x004954be */
    { "CEntityTask::GET_GOOD_CHANGE_JOB", 20, RowForm::DirectKey, NameAssign::Operator }, /* 0x0049553f */
    { "CEntityTask::PUT_GOOD", 21, RowForm::DirectKey, NameAssign::Operator }, /* 0x004955c0 */
    { "CEntityTask::GET_GOOD", 22, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495641 */
    { "CEntityTask::LOAD_GOOD", 23, RowForm::DirectKey, NameAssign::Operator }, /* 0x004956c2 */
    { "CEntityTask::CHECKIN", 24, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495743 */
    { "CEntityTask::PLANT", 25, RowForm::DirectKey, NameAssign::Operator }, /* 0x004957c4 */
    { "CEntityTask::CHANGE_JOB", 26, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495845 */
    { "CEntityTask::IDLE", 27, RowForm::DirectKey, NameAssign::Operator }, /* 0x004958c6 */
    { "CEntityTask::WORK_ON_ENTITY", 28, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495947 */
    { "CEntityTask::WORK_ON_ENTITY_VIRTUAL", 29, RowForm::DirectKey, NameAssign::Operator }, /* 0x004959c8 */
    { "CEntityTask::RESOURCE_GATHERING_VIRTUAL", 30, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495a49 */
    { "CEntityTask::SEARCH", 31, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495aca */
    { "CEntityTask::ATTACK_REACTION", 32, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495b4b */
    { "CEntityTask::HEAL_ENTITY", 34, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495bcc */
    { "CEntityTask::HEAL_ENTITY_VIRTUAL", 35, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495c4d */
    { "CEntityTask::GO_TO_TARGET_ROUGHLY", 37, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495cce */
    { "CEntityTask::CHANGE_TYPE_AT_BARRACKS", 38, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495d4f */
    { "CEntityTask::CHANGE_JOB_COME_TO_WORK", 39, RowForm::DirectKey, NameAssign::Operator }, /* 0x00495dd0 */
};
static_assert(sizeof(CNameValueMap::kRows) / sizeof(CNameValueMap::kRows[0]) == 173, "173 rows, as the original inserts");

/* 0x48FF30 (thiscall, no arguments, plain ret; eax = this) */
CNameValueMap *CNameValueMap::Build()
{
    /* the tree: 0x496410 with two zeroed bytes (compare, allocator) and multi = 0 */
    uint8_t compareByte = 0;
    uint8_t allocatorByte = 0;
    reinterpret_cast<TreeConstructFn>(uintptr_t(EXE_ADDRESS(0x00496410)))(this, &compareByte, 0, &allocatorByte);

    /* the raw object: new(0xC), 0x495E60(object, 1), vptr 0x5D6AD8, owner at +8. If a throw comes later, the original frees
     * the raw memory (its unwind state 1), so the guard does the same until the function returns */
    void *object = reinterpret_cast<OperatorNewFn>(uintptr_t(EXE_ADDRESS(0x005B0242)))(0xC);
    msvc6::UnwindGuard freeObject([&] {
        if (object != nullptr)
            reinterpret_cast<OperatorDeleteFn>(uintptr_t(EXE_ADDRESS(0x005AFEF6)))(object);
    });
    if (object != nullptr) {
        reinterpret_cast<RawObjectConstructFn>(uintptr_t(EXE_ADDRESS(0x00495E60)))(object, 1);
        *reinterpret_cast<CNameValueMap **>(static_cast<uint8_t *>(object) + kRawObjectOwnerOffset) = this;
        *reinterpret_cast<uint32_t *>(object) = kRawObjectVtable;
    }

    /* the name string of the rows (the original's K) and the second pair (its Q: the head pair first, then each row's copy) */
    msvc6::MsvcString name;
    name.InitEmpty();
    msvc6::UnwindGuard destroyName([&] { msvcp_string_dtor(&name); });

    NameValuePair copyPair;
    int32_t headValue = 0;   /* the head pair: an empty name and value 0, built by the original and not inserted */
    reinterpret_cast<PairMakeFn>(uintptr_t(EXE_ADDRESS(0x004970F0)))(&copyPair, &name, &headValue);
    msvc6::UnwindGuard releaseCopy([&] { reinterpret_cast<PairReleaseFn>(uintptr_t(EXE_ADDRESS(0x00496040)))(&copyPair); });

    NameValueInsertResult insertResult{};
    NameValueInsertResult insertResultCopy{};

    for (const Row &row : kRows) {
        switch (row.nameAssign) {
        case NameAssign::Length:
            msvcp_string_assign(&name, row.name, CStringLength(row.name));   /* 0x5C156C */
            break;
        case NameAssign::Operator:
            ((StringAssignCStrFn)IAT_PTR(EXE_ADDRESS(0x005C13C0)))(&name, row.name);      /* operator=(const char *) */
            break;
        case NameAssign::AssignCString:
            ((StringAssignCStrFn)IAT_PTR(EXE_ADDRESS(0x005C1510)))(&name, row.name);      /* assign(const char *) */
            break;
        }

        NameValuePair pair;
        int32_t value = row.value;
        reinterpret_cast<PairMakeFn>(uintptr_t(EXE_ADDRESS(0x004970F0)))(&pair, &name, &value);
        msvc6::UnwindGuard tidyPair([&] { msvcp_string_tidy(&pair.name, true); });

        if (row.form == RowForm::DirectKey) {
            reinterpret_cast<PairCopyFn>(uintptr_t(EXE_ADDRESS(0x00496080)))(&copyPair, &pair);
            reinterpret_cast<PairReleaseFn>(uintptr_t(EXE_ADDRESS(0x00496040)))(&pair);
            reinterpret_cast<PairAssignFn>(uintptr_t(EXE_ADDRESS(0x00497240)))(&pair, &copyPair);
            reinterpret_cast<MapInsertFn>(uintptr_t(EXE_ADDRESS(0x004962D0)))(this, &insertResult, &pair);
            tidyPair.Dismiss();
            reinterpret_cast<PairReleaseFn>(uintptr_t(EXE_ADDRESS(0x004961E0)))(&pair);
        } else {
            /* copy the name to the second pair, take the value aside, rebuild the pair's name from the copy, insert */
            msvcp_string_assign_substr(&copyPair.name, &pair.name, 0, MSVCP60_npos);   /* 0x5C1594 */
            int32_t savedValue = pair.value;
            msvcp_string_tidy(&pair.name, true);                                        /* 0x5C153C */
            msvcp_string_copy_ctor(&pair.name, &copyPair.name);                         /* 0x5C13B0 */
            pair.value = savedValue;
            reinterpret_cast<MapInsertFn>(uintptr_t(EXE_ADDRESS(0x00496450)))(this, &insertResult, &pair);
            reinterpret_cast<InsertResultCopyFn>(uintptr_t(EXE_ADDRESS(0x004966A0)))(&insertResultCopy, &insertResult, &insertResult.inserted);
            tidyPair.Dismiss();
            msvcp_string_tidy(&pair.name, true);
        }
    }

    reinterpret_cast<PairReleaseFn>(uintptr_t(EXE_ADDRESS(0x00496040)))(&copyPair);
    releaseCopy.Dismiss();
    destroyName.Dismiss();
    msvcp_string_dtor(&name);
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
