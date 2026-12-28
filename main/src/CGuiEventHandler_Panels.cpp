/* CGuiEventHandler_Panels.cpp - the handler's three panel messages: 0x560D90 (open the panel of an object type), 0x5618F0
 * (refresh it) and 0x561B10 (refresh the info panel). The dialog procedures and refresh functions are passed or called by
 * their original addresses. */
#include "engine/ExeImage.hpp"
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

namespace {
/* the dialog of an object type: its id, its procedure, and whether 0x560960 runs first */
struct TypePanel {
    int32_t  type;
    int32_t  dialog;
    uint32_t procedure;
    bool     reset;
};

const TypePanel kTypePanels[] = {
    {0, 0x0F, EXE_ADDRESS(0x00528320), true},   {1, 0x0E, reinterpret_cast<uint32_t>(S4R_Dialog0E_MessageProc), true},   {2, 0x12, reinterpret_cast<uint32_t>(S4R_Dialog12_MessageProc), true},   {3, 0x13, reinterpret_cast<uint32_t>(S4R_Dialog13_MessageProc), true},
    {4, 0x10, reinterpret_cast<uint32_t>(S4R_Dialog10_MessageProc), true},   {5, 0x11, reinterpret_cast<uint32_t>(S4R_Dialog11_MessageProc), true},   {6, 0x17, reinterpret_cast<uint32_t>(S4R_Dialog17_MessageProc), true},   {7, 0x16, reinterpret_cast<uint32_t>(S4R_Dialog16_MessageProc), true},
    {8, 0x14, reinterpret_cast<uint32_t>(S4R_Dialog14_MessageProc), true},   {9, 0x18, reinterpret_cast<uint32_t>(S4R_Dialog18_MessageProc), true},   {10, 0x2B, EXE_ADDRESS(0x0052F840), false}, {18, 0x2D, reinterpret_cast<uint32_t>(S4R_Dialog2D_MessageProc), true},
    {19, 0x2C, reinterpret_cast<uint32_t>(S4R_Dialog2C_MessageProc), true},  {20, 0x28, EXE_ADDRESS(0x0052F2A0), true},  {21, 0x29, reinterpret_cast<uint32_t>(S4R_Dialog29_MessageProc), true},  {22, 0x29, reinterpret_cast<uint32_t>(S4R_Dialog29_MessageProc), true},
    {23, 0x2A, reinterpret_cast<uint32_t>(S4R_Dialog2A_MessageProc), true},  {24, 0x29, reinterpret_cast<uint32_t>(S4R_Dialog29_MessageProc), true},  {29, 0x1F, EXE_ADDRESS(0x00568400), false}, {30, 0x1E, EXE_ADDRESS(0x00567D90), false},
    {31, 0x20, EXE_ADDRESS(0x0055D200), false}, {32, 0x1B, EXE_ADDRESS(0x005541F0), false}, {33, 0x19, reinterpret_cast<uint32_t>(S4R_Dialog19_MessageProc), false}, {34, 0x1A, reinterpret_cast<uint32_t>(S4R_Dialog1A_MessageProc), false},
    {36, 0x4D, EXE_ADDRESS(0x0055CD00), false},
};
constexpr int32_t kSubTypeSwitch = 28; /* this type picks its dialog by the signed byte at +8 of the record */
const TypePanel kSubPanels[] = {
    {0, 0x09, reinterpret_cast<uint32_t>(S4R_Dialog09_MessageProc), false}, {1, 0x0B, reinterpret_cast<uint32_t>(S4R_Dialog0B_MessageProc), false}, {2, 0x0A, reinterpret_cast<uint32_t>(S4R_Dialog0A_MessageProc), false},
    {3, 0x0C, reinterpret_cast<uint32_t>(S4R_Dialog0C_MessageProc), false}, {4, 0x0D, reinterpret_cast<uint32_t>(S4R_Dialog0D_MessageProc), false},
};

/* the refresh function of each type, 0 for none */
const uint32_t kTypeRefresh[] = {
    EXE_ADDRESS(0x005281C0), EXE_ADDRESS(0x00527850), EXE_ADDRESS(0x0052AF70), EXE_ADDRESS(0x0052B670), EXE_ADDRESS(0x00528AC0), EXE_ADDRESS(0x0052A450), EXE_ADDRESS(0x0052E060), EXE_ADDRESS(0x00526F00),
    EXE_ADDRESS(0x0052CA20), EXE_ADDRESS(0x0052C0B0), 0,          EXE_ADDRESS(0x005530C0), EXE_ADDRESS(0x0054CE70), EXE_ADDRESS(0x005502F0), EXE_ADDRESS(0x0054F510), EXE_ADDRESS(0x0054B200),
    EXE_ADDRESS(0x0054A790), EXE_ADDRESS(0x0054D6A0), EXE_ADDRESS(0x0052D170), EXE_ADDRESS(0x0052DBB0), EXE_ADDRESS(0x0052F130), EXE_ADDRESS(0x0052E850), EXE_ADDRESS(0x0052E850), EXE_ADDRESS(0x00528650),
    EXE_ADDRESS(0x0052E850), EXE_ADDRESS(0x00551290), EXE_ADDRESS(0x00552310), EXE_ADDRESS(0x0054E140), 0,          EXE_ADDRESS(0x00568260), EXE_ADDRESS(0x00567A40), EXE_ADDRESS(0x0055CE70),
    EXE_ADDRESS(0x00553FA0), EXE_ADDRESS(0x0056CBB0), EXE_ADDRESS(0x0055D780), 0,          EXE_ADDRESS(0x0055CBC0),
};
constexpr uint32_t kRecordTypeCount = 0x26;      /* the switch of 0x5618F0 covers 0..0x25 */
constexpr uint32_t kDialog30Type = 0x25;         /* runs 0x55EF80 when dialog30 is open */
const uint32_t     kSubTypeRefresh[] = {EXE_ADDRESS(0x00554920), EXE_ADDRESS(0x00555CA0), EXE_ADDRESS(0x00557C60), EXE_ADDRESS(0x0055A4B0), EXE_ADDRESS(0x00559150)};

void CallRefresh(uint32_t address)
{
    reinterpret_cast<void (CC_CDECL *)()>(address)();
}

void OpenPanel(CGuiEventHandler &self, const TypePanel &panel)
{
    if (panel.reset)
        S4R_CGuiEventHandler_ResetPanelDialogs(&self);
    engine::IGuiEngine::Current()->OpenDialog(panel.dialog, reinterpret_cast<GuiDialogProc>(panel.procedure));
    self.panelDialog = panel.dialog;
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
            if (panel.type == sub)
                OpenPanel(*this, panel);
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
            CallRefresh(kSubTypeRefresh[sub]);
        return;
    }
    if (type == kDialog30Type) {
        if (dialog30 != -1)
            S4R_RefreshGoodsStatisticTexts();
        return;
    }
    if (kTypeRefresh[type] != 0)
        CallRefresh(kTypeRefresh[type]);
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
