/* game/roles/CWarriorBehavior_RecordInit.cpp - CWarriorBehavior::InitRecordTable, the static initializer of the warrior-state
   record table 0x778A68 (21 records of 100 bytes; the layout is CWarriorBehavior::Record).

   0x47A5F0 (cdecl, no arguments; plain ret; no result): the body of the entry 0x47A5E0, which the start-up code calls from its
   static-initializer table at 0x625460. It stores all 525 dwords of the 21 records, and the rows below are what the listing stores, state by state.

   Row columns, in the Record layout: canSearch, keepsTarget, findNear, findFar, engageArg, refusedClasses, range18, level1C,
   range20, farRange, classPriority[15]. The first four are the handlers (the rows name our functions). Open point: 0x47B4C0 is stored as
   canSearch in most states, but CWarriorBehavior.hpp names it BlockInfluenceAboveTeam (a stdcall helper), which does not fit
   a canSearch of this shape; the words are copied as the listing stores them. */
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "msvc6.h"
#include "game/roles/CWarriorBehavior.hpp"

namespace game {
namespace roles {

namespace {

/* a record as the initializer stores it: the four handlers, then the other 21 dwords. Function pointers as void * keep the
   table constant-initialised (the DLL runs no dynamic initializers). */
struct InitialRecord {
    void *canSearch;
    void *keepsTarget;
    void *findNear;
    void *findFar;
    uint32_t words[21];
};
static_assert(sizeof(InitialRecord) == sizeof(CWarriorBehavior::Record), "an initial record is a record");

const InitialRecord kInitialRecords[21] = {
    /* state 0 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 1 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 2 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindNearTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x02019C03, 0x00000000, 0x00000001, 0x00000001, 0x0000000D, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000003, 0x00000003, 0x00000000, 0x00000000, 0x00000000, 0x00000006, 0x00000001}},
    /* state 3 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedOrFlyingTarget, (void *)S4R_CWarriorBehavior_FindFarOrFlyingTarget,
        {0x00000000, 0x0202B003, 0x00000000, 0x00000004, 0x0000000D, 0x0000000F, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000003, 0x00000003, 0x00000000, 0x00000000, 0x00000006, 0x00000000, 0x00000001}},
    /* state 4 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 5 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindNearTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x0201BC03, 0x00000000, 0x00000001, 0x00000001, 0x0000000D, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000003, 0x00000003, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000001}},
    /* state 6 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 7 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 8 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x0202E0FF, 0x00000000, 0x00000001, 0x00000014, 0x00000014, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000008, 0x00000008, 0x00000006, 0x00000002, 0x00000003, 0x00000000, 0x00000000}},
    /* state 9 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 10 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x0202E0FF, 0x00000000, 0x00000001, 0x00000014, 0x0000001E, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000008, 0x00000002, 0x00000003, 0x00000000, 0x00000000}},
    /* state 11 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 12 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 13 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindNearTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x0201FF03, 0x00000000, 0x00000001, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 14 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 15 */ {(void *)S4R_CWarriorBehavior_AlwaysSearches, (void *)S4R_CWarriorBehavior_KeepsTargetOrPatient, (void *)S4R_CWarriorBehavior_FindNearPatientOrTarget, (void *)S4R_CWarriorBehavior_FindFarPatientOrTarget,
        {0x00000001, 0x0201BF03, 0x00000000, 0x00000001, 0x00000001, 0x0000000D, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000006, 0x00000001}},
    /* state 16 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_NeverKeepsTarget, (void *)S4R_CWarriorBehavior_FindNearBuildingOrRanged, (void *)S4R_CWarriorBehavior_FindFarBuildingOrTarget,
        {0x00000004, 0x0201BC03, 0x00000000, 0x00000001, 0x00000002, 0x0000000D, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000003, 0x00000003, 0x00000000, 0x00000000, 0x00000000, 0x00000006, 0x00000001}},
    /* state 17 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000003, 0x0202BF03, 0x00000000, 0x00000003, 0x00000008, 0x0000000D, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000001}},
    /* state 18 */ {(void *)S4R_CWarriorBehavior_BlockFlagForPlayer, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000004, 0x0200FFFE, 0x00000000, 0x00000001, 0x00000003, 0x0000000A, 0x00000008, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 19 */ {(void *)S4R_CWarriorBehavior_AlwaysSearches, (void *)S4R_CWarriorBehavior_NeverKeepsTarget, (void *)S4R_CWarriorBehavior_FindAdjacentBuilding, (void *)S4R_CWarriorBehavior_FindFarBuilding,
        {0x00000004, 0x0200FFFE, 0x00000000, 0x00000001, 0x00000003, 0x0000000A, 0x00000008, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000}},
    /* state 20 */ {(void *)S4R_CWarriorBehavior_BlockInfluenceAboveTeam, (void *)S4R_CWarriorBehavior_InReach, (void *)S4R_CWarriorBehavior_FindRangedTarget, (void *)S4R_CWarriorBehavior_FindFarTarget,
        {0x00000003, 0x0202BF03, 0x00000000, 0x00000004, 0x0000000A, 0x0000000F, 0x00000000, 0x00000000, 0x00000006, 0x00000006, 0x00000005, 0x00000004, 0x00000005, 0x00000002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000001}},
};

#if S4R_PLAYER_MANACOPTERS
/* the warrior states of the race soldiers with a ranged weapon (CWarriorBehavior::Init maps the kinds to them) */
constexpr int kBlowgunWarriorState = 0x11;
constexpr int kBackpackCatapultistState = 0x14;

/* the searches that include flying entities, as the bowmen (state 3) have them */
const auto kFindRangedOrFlyingTarget = &S4R_CWarriorBehavior_FindRangedOrFlyingTarget; /* 0x47C2B0 */
const auto kFindFarOrFlyingTarget = &S4R_CWarriorBehavior_FindFarOrFlyingTarget; /* 0x47C950 */
#endif

}

void CWarriorBehavior::InitRecordTable()
{
    __builtin_memcpy(RecordStorage(), kInitialRecords, sizeof kInitialRecords);
#if S4R_PLAYER_MANACOPTERS
    /* not in the original: blowgun warriors and backpack catapultists attack flying entities too, such as the cheat's manacopters */
    Record *const records = reinterpret_cast<Record *>(RecordStorage());
    const int flyingAwareStates[] = {kBlowgunWarriorState, kBackpackCatapultistState};
    for (const int state : flyingAwareStates) {
        records[state].findNear = reinterpret_cast<decltype(Record::findNear)>(kFindRangedOrFlyingTarget);
        records[state].findFar = reinterpret_cast<decltype(Record::findFar)>(kFindFarOrFlyingTarget);
    }
#endif
}

}
}

void CC_CDECL S4R_CWarriorBehavior_InitRecordTable()
{
    game::roles::CWarriorBehavior::InitRecordTable();
    S4R_NO_TAIL_JUMP();
}
