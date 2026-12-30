/**
 * @file CInputProcessor.cpp
 * @brief CInputProcessor (global namespace): the destructor body, the list helper and the deleting destructor.
 */

/*
 * CInputProcessor.cpp - the body (0x4AA5F0) releases in this order: the list at +8 (ClearQueue, then the list block itself,
 * then +8 is zeroed), the block at +0x58 (then +0x58, +0x5C and +0x60 are zeroed), and the block at +4 (after the final vtable
 * store). The original's EH frame (fs:[0] push and restore) only matters when an exception passes through; a destructor here
 * does not throw, so the frame is not reproduced.
 */
#include "s4.h"
#include "CInputProcessor.hpp"

alignas(4) uint8_t game::CInputProcessor::s_storage[0x80];

namespace game {

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void CInputProcessor::ClearQueue(void *qv)
{
    uint8_t *q = static_cast<uint8_t *>(qv);
    void *buf = *reinterpret_cast<void **>(q + 4);
    if (buf)
        OPERATOR_DELETE(buf);

    uint8_t *sentinel = *reinterpret_cast<uint8_t **>(q + 0x10);
    uint8_t *node = *reinterpret_cast<uint8_t **>(sentinel);
    while (node != sentinel) {
        uint8_t *next = *reinterpret_cast<uint8_t **>(node);
        uint8_t *prev = *reinterpret_cast<uint8_t **>(node + 4);
        /* unlink: prev->next = next; next->prev = prev */
        *reinterpret_cast<uint8_t **>(prev) = next;
        *reinterpret_cast<uint8_t **>(next + 4) = prev;
        OPERATOR_DELETE(node);
        (*reinterpret_cast<int *>(q + 0x14))--;
        node = next;
    }
    OPERATOR_DELETE(sentinel);
    *reinterpret_cast<void **>(q + 0x10) = NULL;
    *reinterpret_cast<int *>(q + 0x14) = 0;
}

CInputProcessor::~CInputProcessor()
{
    /* the list owned at +8 */
    if (stateMachine) {
        ClearQueue(stateMachine);
        OPERATOR_DELETE(stateMachine);
        stateMachine = NULL;
    }

    /* the block of boxIds is freed without a null test in the original; operator delete takes a null pointer */
    OPERATOR_DELETE(boxIds.first);
    boxIds.first = NULL;
    boxIds.last = NULL;
    boxIds.end = NULL;
}

/* 0x4AA680 (see the header): (offset, handler) pairs of the 84 dword stores into the block at +4 */
struct HandlerStore {
    uint32_t    offset;
    const void *handler;
};
static const HandlerStore kBlockStores[] = {
    {0, reinterpret_cast<const void *>(&S4R_CInputProcessor_InternalErrorReturnFalse)},
    {4, reinterpret_cast<const void *>(&S4R_CInputProcessor_NotifySelectionReset)},
    {68, reinterpret_cast<const void *>(&S4R_CInputProcessor_ClearIdsAndNotify)},
    {12, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnTrue)},
    {16, reinterpret_cast<const void *>(&S4R_CInputProcessor_EnterBuildingPlacement)},
    {20, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendPlaceBuilding)},
    {24, reinterpret_cast<const void *>(&S4R_CInputProcessor_ShowWorkingArea)},
    {28, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendWorkingArea)},
    {32, reinterpret_cast<const void *>(&S4R_CInputProcessor_CallFirstSelectedObject)},
    {36, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138AOrDispatch)},
    {40, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendSwitchBuildingStatus)},
    {44, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138C)},
    {48, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextBuilding)},
    {52, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextBuildingOrder_B0C0)},
    {60, reinterpret_cast<const void *>(&S4R_CInputProcessor_CenterViewOnBuilding)},
    {56, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextVehicle)},
    {64, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetLogicCallback)},
    {72, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A7)},
    {76, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A8)},
    {84, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginTradeDestinationMode)},
    {88, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTradeDestination)},
    {92, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTradeAmount)},
    {96, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138F)},
    {100, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1390)},
    {104, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13BA)},
    {108, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginBoxSelection)},
    {112, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectPickedObject)},
    {116, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectAtPosition)},
    {120, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectGroup)},
    {124, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnFalse124)},
    {128, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendStoreGroup)},
    {132, reinterpret_cast<const void *>(&S4R_CInputProcessor_CenterViewOnSelection)},
    {136, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrder)},
    {140, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnFalse140)},
    {144, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrderWithoutPosition)},
    {148, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginMoveWithModifier8Mode)},
    {152, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrderMode8)},
    {160, reinterpret_cast<const void *>(&S4R_CInputProcessor_RemoveSelectedByHealth)},
    {164, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendDismissSpecialists)},
    {80, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetRecordStatistics)},
    {224, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterEconomyGameInfo)},
    {156, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendEvent260AndRegister)},
    {192, reinterpret_cast<const void *>(&S4R_CInputProcessor_ApplySelectionAction)},
    {196, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A3AtCursor)},
    {168, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetOrderArgument)},
    {172, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendCastSpell)},
    {296, reinterpret_cast<const void *>(&S4R_CInputProcessor_ToggleInfoDetail)},
    {176, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterSettlerStatisticInfo)},
    {180, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterFreeCarrierInfo)},
    {184, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterSettlerProductionInfo)},
    {188, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendEvent278)},
    {200, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGoodsStatisticInfo)},
    {204, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterTransportPriorityInfo)},
    {208, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGoodDistributionInfo)},
    {216, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendSupplyPriorities)},
    {212, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTransportPriority)},
    {272, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendRecruitSpecialist)},
    {276, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendProduceOrder)},
    {280, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AA)},
    {284, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AB)},
    {288, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendStorageAcceptance)},
    {292, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendWorkshopOrder)},
    {328, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendCancelWorkshopVehicle)},
    {300, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AFAtCursor)},
    {228, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterMagicSpellInfo)},
    {232, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGroupInfo)},
    {236, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddSoldierInfo)},
    {240, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddToolInfo)},
    {244, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterWeaponInfo)},
    {248, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterPortGoodsOutInfo)},
    {252, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterPortGoodsTradeInfo)},
    {256, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterStorageInfo)},
    {260, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterEyeCatcherInfo)},
    {264, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddVehicleInfo)},
    {268, reinterpret_cast<const void *>(&S4R_CInputProcessor_ClearSelectionRefresh)},
    {304, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1394OrEmpty)},
    {308, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1393AndEmpty)},
    {312, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1395OrClear)},
    {316, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1391ForEach)},
    {320, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1392ForEach)},
    {324, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendDestroyVehicles)},
    {8, reinterpret_cast<const void *>(&S4R_CInputProcessor_EmptySelectionReturnFalse)},
    {332, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginCameraTargetMode)},
    {336, reinterpret_cast<const void *>(&S4R_CInputProcessor_PickTileObjects)},
};

void *CInputProcessor::InstallHandlerTable()
{
    uint8_t *const block = handlerTable;
    for (const HandlerStore &store : kBlockStores) {
        *reinterpret_cast<const void **>(block + store.offset) = store.handler;
    }
    return block;
}

}

void CC_THISCALL S4R_CInputProcessor_DtorBody(game::CInputProcessor *self)
{
    self->CInputProcessor::~CInputProcessor();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_CInputProcessor_DeletingDestructor(game::CInputProcessor *self, uint8_t flags)
{
    self->CInputProcessor::~CInputProcessor();
    if (flags & 1)
        OPERATOR_DELETE(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_CInputProcessor_InstallHandlerTable(game::CInputProcessor *self)
{
    self->CInputProcessor::InstallHandlerTable();
    S4R_NO_TAIL_JUMP();
}
