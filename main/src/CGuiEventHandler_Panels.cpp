/* CGuiEventHandler_Panels.cpp - the handler's three panel messages: 0x560D90 (open the panel of an object type), 0x5618F0
 * (refresh it) and 0x561B10 (refresh the info panel). The tables hold the rebuilt dialog procedures and
 * refresh functions. */
#include "game/BuildMenuDialog.hpp"
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshPanelReset.hpp"
#include "game/GuiRefreshGoodsStatistic.hpp"
#include "game/GuiRefreshDialog24Buttons.hpp"
#include "game/GuiRefreshOptions.hpp"
#include "game/GuiRefreshDialog3A.hpp"
#include "game/GuiRefreshInGameSave.hpp"
#include "game/info/CInfoPanel.hpp"
#include "game/states/dialogproc/InGameMessageDialogsStorageWorkshop.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiRefreshBuildingSite.hpp"
#include "game/GuiRefreshBuildings.hpp"
#include "game/GuiRefreshDialog11.hpp"
#include "game/GuiRefreshDialog13.hpp"
#include "game/GuiRefreshDialog1A.hpp"
#include "game/GuiRefreshDialog20.hpp"
#include "game/GuiRefreshDialog29Goods.hpp"
#include "game/GuiRefreshDialog2DPanel.hpp"
#include "game/GuiRefreshDialog36Flags.hpp"
#include "game/GuiRefreshDialog38.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/GuiRefreshPanels.hpp"
#include "game/GuiRefreshRaceRows.hpp"
#include "game/GuiRefreshResourceCollector.hpp"
#include "game/GuiRefreshSelectionInfo.hpp"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/GuiRefreshTradeStats.hpp"
#include "game/GuiRefreshUnits.hpp"
#include "game/GuiRefreshWorkshop.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/states/dialogproc/GuiDialogMessageProcs.hpp"
#include "engine/GuiDialog.hpp"

namespace BuildMenuDialog = game::BuildMenuDialog;

namespace {
/* the dialog of an object type: its id, its procedure, and whether 0x560960 runs first */
struct TypePanel {
    int32_t  type;
    engine::GuiDialog  dialog;
    GuiDialogProc procedure;
    bool     reset;
};

const TypePanel kTypePanels[] = {
    {0, engine::GuiDialog::Dialog0F, S4R_Building_MessageProc, true},   {1, engine::GuiDialog::Dialog0E, S4R_BuildingSite_MessageProc, true},   {2, engine::GuiDialog::Dialog12, S4R_WorkingArea_MessageProc, true},   {3, engine::GuiDialog::Dialog13, S4R_WorkUpBuilding_MessageProc, true},
    {4, engine::GuiDialog::Dialog10, S4R_Storage_MessageProc, true},   {5, engine::GuiDialog::Dialog11, S4R_Trade_MessageProc, true},   {6, engine::GuiDialog::Dialog17, S4R_StorageStatistic_MessageProc, true},   {7, engine::GuiDialog::Dialog16, S4R_Barracks_MessageProc, true},
    {8, engine::GuiDialog::Dialog14, S4R_Temple_MessageProc, true},   {9, engine::GuiDialog::Dialog18, S4R_Workshop_MessageProc, true},   {10, engine::GuiDialog::Dialog2B, S4R_CrushConfirm_MessageProc, false}, {18, engine::GuiDialog::Dialog2D, S4R_SoldierSelection_MessageProc, true},
    {19, engine::GuiDialog::Dialog2C, S4R_SpecialistSelection_MessageProc, true},  {20, engine::GuiDialog::Dialog28, S4R_WarMachine_MessageProc, true},  {21, engine::GuiDialog::Dialog29, S4R_Transport_MessageProc, true},  {22, engine::GuiDialog::Dialog29, S4R_Transport_MessageProc, true},
    {23, engine::GuiDialog::Dialog2A, S4R_VehicleCargo_MessageProc, true},  {24, engine::GuiDialog::Dialog29, S4R_Transport_MessageProc, true},  {29, engine::GuiDialog::Dialog1F, S4R_JobOverview_MessageProc, false}, {30, engine::GuiDialog::Dialog1E, S4R_Specialist_MessageProc, false},
    {31, engine::GuiDialog::Dialog20, S4R_BasicOccupation_MessageProc, false}, {32, engine::GuiDialog::Dialog1B, S4R_GoodsMenu_MessageProc, false}, {33, engine::GuiDialog::Dialog19, S4R_TransportPriority_MessageProc, false}, {34, engine::GuiDialog::Dialog1A, S4R_Distribution_MessageProc, false},
    {36, engine::GuiDialog::Dialog4D, S4R_CInfoPanel_DialogProc, false},
};
constexpr int32_t kSubTypeSwitch = 28; /* this type picks its dialog by the signed byte at +8 of the record */
const TypePanel kSubPanels[] = {
    {0, BuildMenuDialog::Basic, S4R_BuildBasic_MessageProc, false},
    {1, BuildMenuDialog::Food, S4R_BuildFood_MessageProc, false},
    {2, BuildMenuDialog::Metal, S4R_BuildMetal_MessageProc, false},
    {3, BuildMenuDialog::Transport, S4R_BuildTransport_MessageProc, false},
    {4, BuildMenuDialog::Military, S4R_BuildMilitary_MessageProc, false},
};

/* the refresh function of each type, 0 for none */
typedef void (CC_CDECL *RefreshFunction)();
const RefreshFunction kTypeRefresh[] = {
    &S4R_RefreshEyeCatcherStats, &S4R_RefreshBuildingSitePanel, &S4R_RefreshResourceCollectorPanel, &S4R_RefreshDialog13Panel, &S4R_RefreshRaceRows, &S4R_RefreshTradeStatPanel, &S4R_RefreshStorageStats, &S4R_RefreshBarracksStats,
    &S4R_RefreshSelectionInfo, reinterpret_cast<RefreshFunction>(&S4R_RefreshWorkshopPanel), 0,          &S4R_RefreshDialog2EEnables, &S4R_RefreshCountLabels, &S4R_RefreshDialog36Flags, &S4R_RefreshDialog35Counts, &S4R_RefreshSelectionFlags,
    &S4R_RefreshDialog30Counts, &S4R_RefreshVehicleBarLabels, &S4R_RefreshDialog2DPanel, &S4R_RefreshDialog2CRows, &S4R_RefreshDialog28Rows, &S4R_RefreshDialog29Goods, &S4R_RefreshDialog29Goods, &S4R_RefreshDialog2ALabels,
    &S4R_RefreshDialog29Goods, &S4R_RefreshDialog37Images, &S4R_RefreshDialog38Texts, &S4R_RefreshEyeCatcherTexts, 0,          &S4R_RefreshDialog1FValues, &S4R_RefreshDialog1ERows, &S4R_RefreshDialog20Values,
    &S4R_RefreshGoodsSelection, &S4R_CEcoSector_RefreshTransportButtons, &S4R_RefreshDialog1ASliders, 0,          &S4R_CInfoPanel_RefreshCountRows,
};
constexpr uint32_t kRecordTypeCount = 0x26;      /* the switch of 0x5618F0 covers 0..0x25 */
constexpr uint32_t kDialog30Type = 0x25;         /* runs 0x55EF80 when dialog30 is open */
const RefreshFunction kSubTypeRefresh[] = {&S4R_RefreshDialog9Rows, &S4R_RefreshDialog11Rows, &S4R_RefreshDialog10Rows, &S4R_RefreshDialog12Rows, &S4R_RefreshDialog13Rows};

/* false when the dialog was open already: the GUI engine then leaves it as it is and sends it no message for its texts */
bool OpenPanel(CGuiEventHandler &self, const TypePanel &panel)
{
    if (panel.reset)
        S4R_CGuiEventHandler_ResetPanelDialogs(&self);
    const bool opened = engine::IGuiEngine::Current()->OpenDialog(panel.dialog, panel.procedure);
    self.panelDialog = panel.dialog;
    return opened;
}

/* the message's lParam record: the key dword, the type dword and, for type 28, a signed byte */
const int32_t *Record(const engine::CEvn_Event &message)
{
    return reinterpret_cast<const int32_t *>(message.lParam);
}
}

void CGuiEventHandler::OpenTypePanel(const engine::CEvn_Event &message)
{
    const int32_t *const record = Record(message);
    if (record == nullptr)
        return;
    if (panelDialog != engine::GuiDialog::None) {
        engine::IGuiEngine::Current()->CloseDialog(panelDialog);
        panelDialog = engine::GuiDialog::None;
    }
    const int32_t type = record[1];
    if (type == kSubTypeSwitch) {
        const int32_t sub = static_cast<int8_t>(record[2]);
        for (const TypePanel &panel : kSubPanels) {
            /* rebuild only: at the start of a game the first build menu is open before its record is filled, and would stay
               without counts until the periodic refresh */
            if (panel.type == sub && !OpenPanel(*this, panel))
                RefreshTypePanel(message);
        }
        return;
    }
    for (const TypePanel &panel : kTypePanels) {
        if (panel.type == type) {
            OpenPanel(*this, panel);
            return;
        }
    }
}

void CGuiEventHandler::RefreshTypePanel(const engine::CEvn_Event &message)
{
    const int32_t *const record = Record(message);
    if (record == nullptr)
        return;
    const uint32_t type = static_cast<uint32_t>(record[1]);
    if (type >= kRecordTypeCount)
        return;
    if (type == static_cast<uint32_t>(kSubTypeSwitch)) {
        const uint32_t sub = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(record[2])));
        if (sub < sizeof(kSubTypeRefresh) / sizeof(kSubTypeRefresh[0]))
            kSubTypeRefresh[sub]();
        return;
    }
    if (type == kDialog30Type) {
        if (dialog30 != engine::GuiDialog::None)
            S4R_RefreshGoodsStatisticTexts();
        return;
    }
    if (kTypeRefresh[type] != nullptr)
        kTypeRefresh[type]();
}

void CGuiEventHandler::RefreshInfoPanel(const engine::CEvn_Event &message)
{
    const int32_t *const record = Record(message);
    if (record == nullptr)
        return;
    switch (static_cast<uint32_t>(record[0])) {
    case 0: S4R_RefreshDialog24Buttons(); break;
    case 1: S4R_RefreshSoundDialog25Values(); break;
    case 2: S4R_RefreshOptionsDialog26Values(); break;
    case 3: S4R_RefreshOptionsDialog27Checks(); break;
    case 4:
        S4R_RefreshDialog3ARows();
        S4R_RefreshInGameSaveDialog();
        break;
    case 5: S4R_RefreshInGameSaveDialog(); break;
    default: break;
    }
}

void CC_THISCALL S4R_CGuiEventHandler_OpenTypePanel(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    self->OpenTypePanel(*message);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGuiEventHandler_RefreshTypePanel(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    self->RefreshTypePanel(*message);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CGuiEventHandler_RefreshInfoPanel(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    self->RefreshInfoPanel(*message);
    S4R_NO_TAIL_JUMP();
}
