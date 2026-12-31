/* game/tasks/EntityTaskType.hpp - what a task does (CEntityTask::type, the "task" attribute of JobInfo.xml). A vehicle keeps
   the type of its current task. Numbers and names from the name table (CNameValueMap); 36 has no name there. */
#pragma once

#include <stdint.h>

namespace game::tasks {

enum class EntityTaskType : uint8_t {
    GoVirtual = 0x00,   /* GO_VIRTUAL */
    WorkVirtual = 0x01,   /* WORK_VIRTUAL */
    WaitVirtual = 0x02,   /* WAIT_VIRTUAL */
    ProduceVirtual = 0x03,   /* PRODUCE_VIRTUAL */
    PutGoodVirtual = 0x04,   /* PUT_GOOD_VIRTUAL */
    GetGoodVirtual = 0x05,   /* GET_GOOD_VIRTUAL */
    Go = 0x06,   /* GO */
    GoToPos = 0x07,   /* GO_TO_POS */
    GoToDestination = 0x08,   /* GO_TO_DESTINATION */
    GuardDestination = 0x09,   /* GUARD_DESTINATION */
    GoToTarget = 0x0A,   /* GO_TO_TARGET */
    EnterTarget = 0x0B,   /* ENTER_TARGET */
    AttackTarget = 0x0C,   /* ATTACK_TARGET */
    ResourceGathering = 0x0D,   /* RESOURCE_GATHERING */
    GoHome = 0x0E,   /* GO_HOME */
    GoTargetOffset = 0x0F,   /* GO_TARGET_OFFSET */
    Work = 0x10,   /* WORK */
    Wait = 0x11,   /* WAIT */
    GoToSourcePile = 0x12,   /* GO_TO_SOURCE_PILE */
    GoToDestinationPile = 0x13,   /* GO_TO_DESTINATION_PILE */
    GetGoodChangeJob = 0x14,   /* GET_GOOD_CHANGE_JOB */
    PutGood = 0x15,   /* PUT_GOOD */
    GetGood = 0x16,   /* GET_GOOD */
    LoadGood = 0x17,   /* LOAD_GOOD */
    Checkin = 0x18,   /* CHECKIN */
    Plant = 0x19,   /* PLANT */
    ChangeJob = 0x1A,   /* CHANGE_JOB */
    Idle = 0x1B,   /* IDLE */
    WorkOnEntity = 0x1C,   /* WORK_ON_ENTITY */
    WorkOnEntityVirtual = 0x1D,   /* WORK_ON_ENTITY_VIRTUAL */
    ResourceGatheringVirtual = 0x1E,   /* RESOURCE_GATHERING_VIRTUAL */
    Search = 0x1F,   /* SEARCH */
    AttackReaction = 0x20,   /* ATTACK_REACTION */
    GoToPosRoughly = 0x21,   /* GO_TO_POS_ROUGHLY */
    HealEntity = 0x22,   /* HEAL_ENTITY */
    HealEntityVirtual = 0x23,   /* HEAL_ENTITY_VIRTUAL */
    GoToTargetRoughly = 0x25,   /* GO_TO_TARGET_ROUGHLY */
    ChangeTypeAtBarracks = 0x26,   /* CHANGE_TYPE_AT_BARRACKS */
    ChangeJobComeToWork = 0x27,   /* CHANGE_JOB_COME_TO_WORK */
};

}
