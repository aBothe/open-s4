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
#include "msvc6.h"
#include "CInputProcessor.hpp"

alignas(4) uint8_t game::CInputProcessor::s_storage[0x80];

namespace game {

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

void CInputProcessor::ClearQueue(void *qv)
{
    EventStateMachine *const q = static_cast<EventStateMachine *>(qv);
    void *buf = q->transitions;
    if (buf)
        OPERATOR_DELETE(buf);

    msvc6::ListNode<EventStateMachine::Record *> *const sentinel = q->pending.head;
    msvc6::ListNode<EventStateMachine::Record *> *node = sentinel->next;
    while (node != sentinel) {
        msvc6::ListNode<EventStateMachine::Record *> *const next = node->next;
        msvc6::ListNode<EventStateMachine::Record *> *const prev = node->prev;
        /* unlink: prev->next = next; next->prev = prev */
        prev->next = next;
        next->prev = prev;
        OPERATOR_DELETE(node);
        q->pending.size--;
        node = next;
    }
    OPERATOR_DELETE(sentinel);
    q->pending.head = NULL;
    q->pending.size = 0;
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

/* 0x4AA680 (see the header): (index, handler) pairs of the 84 dword stores into the block at +4 */
struct HandlerStore {
    uint32_t    index;
    const void *handler;
};
static const HandlerStore kBlockStores[] = {
    {0, reinterpret_cast<const void *>(&S4R_CInputProcessor_InternalErrorReturnFalse)},
    {1, reinterpret_cast<const void *>(&S4R_CInputProcessor_NotifySelectionReset)},
    {17, reinterpret_cast<const void *>(&S4R_CInputProcessor_ClearIdsAndNotify)},
    {3, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnTrue)},
    {4, reinterpret_cast<const void *>(&S4R_CInputProcessor_EnterBuildingPlacement)},
    {5, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendPlaceBuilding)},
    {6, reinterpret_cast<const void *>(&S4R_CInputProcessor_ShowWorkingArea)},
    {7, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendWorkingArea)},
    {8, reinterpret_cast<const void *>(&S4R_CInputProcessor_CallFirstSelectedObject)},
    {9, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138AOrDispatch)},
    {10, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendSwitchBuildingStatus)},
    {11, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138C)},
    {12, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextBuilding)},
    {13, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextBuildingOrder_B0C0)},
    {15, reinterpret_cast<const void *>(&S4R_CInputProcessor_CenterViewOnBuilding)},
    {14, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectNextVehicle)},
    {16, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetLogicCallback)},
    {18, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A7)},
    {19, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A8)},
    {21, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginTradeDestinationMode)},
    {22, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTradeDestination)},
    {23, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTradeAmount)},
    {24, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder138F)},
    {25, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1390)},
    {26, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13BA)},
    {27, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginBoxSelection)},
    {28, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectPickedObject)},
    {29, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectAtPosition)},
    {30, reinterpret_cast<const void *>(&S4R_CInputProcessor_SelectGroup)},
    {31, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnFalse124)},
    {32, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendStoreGroup)},
    {33, reinterpret_cast<const void *>(&S4R_CInputProcessor_CenterViewOnSelection)},
    {34, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrder)},
    {35, reinterpret_cast<const void *>(&S4R_CInputProcessor_ReturnFalse140)},
    {36, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrderWithoutPosition)},
    {37, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginMoveWithModifier8Mode)},
    {38, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendMoveOrderMode8)},
    {40, reinterpret_cast<const void *>(&S4R_CInputProcessor_RemoveSelectedByHealth)},
    {41, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendDismissSpecialists)},
    {20, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetRecordStatistics)},
    {56, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterEconomyGameInfo)},
    {39, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendEvent260AndRegister)},
    {48, reinterpret_cast<const void *>(&S4R_CInputProcessor_ApplySelectionAction)},
    {49, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13A3AtCursor)},
    {42, reinterpret_cast<const void *>(&S4R_CInputProcessor_SetOrderArgument)},
    {43, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendCastSpell)},
    {74, reinterpret_cast<const void *>(&S4R_CInputProcessor_ToggleInfoDetail)},
    {44, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterSettlerStatisticInfo)},
    {45, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterFreeCarrierInfo)},
    {46, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterSettlerProductionInfo)},
    {47, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendEvent278)},
    {50, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGoodsStatisticInfo)},
    {51, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterTransportPriorityInfo)},
    {52, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGoodDistributionInfo)},
    {54, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendSupplyPriorities)},
    {53, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendTransportPriority)},
    {68, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendRecruitSpecialist)},
    {69, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendProduceOrder)},
    {70, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AA)},
    {71, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AB)},
    {72, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendStorageAcceptance)},
    {73, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendWorkshopOrder)},
    {82, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendCancelWorkshopVehicle)},
    {75, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder13AFAtCursor)},
    {57, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterMagicSpellInfo)},
    {58, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterGroupInfo)},
    {59, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddSoldierInfo)},
    {60, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddToolInfo)},
    {61, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterWeaponInfo)},
    {62, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterPortGoodsOutInfo)},
    {63, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterPortGoodsTradeInfo)},
    {64, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterStorageInfo)},
    {65, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterEyeCatcherInfo)},
    {66, reinterpret_cast<const void *>(&S4R_CInputProcessor_RegisterAddVehicleInfo)},
    {67, reinterpret_cast<const void *>(&S4R_CInputProcessor_ClearSelectionRefresh)},
    {76, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1394OrEmpty)},
    {77, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1393AndEmpty)},
    {78, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1395OrClear)},
    {79, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1391ForEach)},
    {80, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendOrder1392ForEach)},
    {81, reinterpret_cast<const void *>(&S4R_CInputProcessor_SendDestroyVehicles)},
    {2, reinterpret_cast<const void *>(&S4R_CInputProcessor_EmptySelectionReturnFalse)},
    {83, reinterpret_cast<const void *>(&S4R_CInputProcessor_BeginCameraTargetMode)},
    {84, reinterpret_cast<const void *>(&S4R_CInputProcessor_PickTileObjects)},
};

void *CInputProcessor::InstallHandlerTable()
{
    const void **const block = handlerTable;
    for (const HandlerStore &store : kBlockStores) {
        block[store.index] = store.handler;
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
