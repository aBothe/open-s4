/* CGuiEventHandler_Panels.cpp - the handler's three panel messages: 0x560D90 (open the panel of an object type), 0x5618F0
 * (refresh it) and 0x561B10 (refresh the info panel). The tables hold the rebuilt dialog procedures and
 * refresh functions. */
#include "game/BuildMenuDialog.hpp"
#include "s4.h"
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
#include "game/states/InGameMessageDialogsStorageWorkshop.hpp"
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
#include "game/states/GuiDialogMessageProcs.hpp"

using game::BuildMenuDialog;
using game::DialogId;

namespace {
/* the dialog of an object type: its id, its procedure, and whether 0x560960 runs first */
struct TypePanel {
    int32_t  type;
    int32_t  dialog;
    GuiDialogProc procedure;
    bool     reset;
};

const TypePanel kTypePanels[] = {
    {0, 0x0F, S4R_Dialog0F_MessageProc, true},   {1, 0x0E, S4R_Dialog0E_MessageProc, true},   {2, 0x12, S4R_Dialog12_MessageProc, true},   {3, 0x13, S4R_Dialog13_MessageProc, true},
    {4, 0x10, S4R_Dialog10_MessageProc, true},   {5, 0x11, S4R_Dialog11_MessageProc, true},   {6, 0x17, S4R_Dialog17_MessageProc, true},   {7, 0x16, S4R_Dialog16_MessageProc, true},
    {8, 0x14, S4R_Dialog14_MessageProc, true},   {9, 0x18, S4R_Dialog18_MessageProc, true},   {10, 0x2B, S4R_Dialog2B_MessageProc, false}, {18, 0x2D, S4R_Dialog2D_MessageProc, true},
    {19, 0x2C, S4R_Dialog2C_MessageProc, true},  {20, 0x28, S4R_Dialog28_MessageProc, true},  {21, 0x29, S4R_Dialog29_MessageProc, true},  {22, 0x29, S4R_Dialog29_MessageProc, true},
    {23, 0x2A, S4R_Dialog2A_MessageProc, true},  {24, 0x29, S4R_Dialog29_MessageProc, true},  {29, 0x1F, S4R_Dialog1F_MessageProc, false}, {30, 0x1E, S4R_Dialog1E_MessageProc, false},
    {31, 0x20, S4R_Dialog20_MessageProc, false}, {32, 0x1B, S4R_Dialog1B_MessageProc, false}, {33, 0x19, S4R_Dialog19_MessageProc, false}, {34, 0x1A, S4R_Dialog1A_MessageProc, false},
    {36, 0x4D, S4R_CInfoPanel_DialogProc, false},
};
constexpr int32_t kSubTypeSwitch = 28; /* this type picks its dialog by the signed byte at +8 of the record */
const TypePanel kSubPanels[] = {
    {0, DialogId(BuildMenuDialog::Basic), S4R_Dialog09_MessageProc, false},
    {1, DialogId(BuildMenuDialog::Food), S4R_Dialog0B_MessageProc, false},
    {2, DialogId(BuildMenuDialog::Metal), S4R_Dialog0A_MessageProc, false},
    {3, DialogId(BuildMenuDialog::Transport), S4R_Dialog0C_MessageProc, false},
    {4, DialogId(BuildMenuDialog::Military), S4R_Dialog0D_MessageProc, false},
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
    if (panelDialog != -1) {
        engine::IGuiEngine::Current()->CloseDialog(panelDialog);
        panelDialog = -1;
    }
    const int32_t type = record[1];
    if (type == kSubTypeSwitch) {
        const int32_t sub = static_cast<int8_t>(record[2]);
        for (const TypePanel &panel : kSubPanels) {
            /* rebuild only: at the start of a game the first build menu is open before its record is filled, and stays without
               counts until the periodic refresh, which a click on the map cancels */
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
        if (dialog30 != -1)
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
