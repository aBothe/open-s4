/**
 * @file CEcoSector_Priority.cpp
 * @brief CEcoSector: the supply and transport priorities of the sector
 * @details
 *   Hooks: `GetSupplyPriorities` (0x49CC40), `SetSupplyPriorities` (0x49CC70), `ChangeSupplyPriority` (0x49CC90), `GetTransportPriorities` (0x49CCB0),
 *   `ChangeTransportPriority` (0x49CCE0). The changes arrive as the commands 0x13A4 (supply) and 0x13A5 (transport).
 *   0x56CBB0 (RefreshTransportButtons, cdecl) is rebuilt here and is called after a transport change.
 *   The originals leave a value in eax (a count, or what the last call left); the rebuilt members are void, as no reader of eax was found at their call sites.
 *   Selftest against the original code: `tools\test\emu\priority_selftest.py`.
 */
#include "game/InGameDialogState.hpp"
#include "game/info/CTransportpriorityInfo.hpp"
#include "s4.h"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace game::ecosector {

namespace {

/* the transport-priority buttons of the GUI (dialog 0x19) and the tables they are drawn from. The names are not verified:
   they describe what the listing of 0x56CBB0 does with the values. */
constexpr int kTransportDialog  = 0x19;
constexpr int kTransportButtons = 0x2A;
/* the words of the index table (0xA30DA0) that ResetTransportButtonIndices sets to -1 (the listing's count of rep stosd) */
constexpr int kLastIndexResetCount = 0x22;

/* one record of the 20-byte table at 0x602CA4 (the index is the value in 0x7944D8) */
struct TransportButtonRecord {
    int32_t image;    /* +0x00: first argument of SetImages */
    int32_t image2;   /* +0x04: second argument of SetImages */
    int32_t text;     /* +0x08: first argument of SetTooltipID */
    int32_t text2;    /* +0x0C: second argument of SetTooltipID */
    int32_t unused;   /* +0x10 */
};
static_assert(sizeof(TransportButtonRecord) == 0x14, "TransportButtonRecord is 20 bytes");

inline TransportButtonRecord &ButtonRecord(int32_t index) { return reinterpret_cast<TransportButtonRecord *>(0x00602CA4u)[index]; }
inline int32_t &ButtonRecordIndex(int i) { return reinterpret_cast<int32_t *>((reinterpret_cast<uintptr_t>(&::game::info::CTransportpriorityInfo::Instance()) + 0x10u))[i]; }     /* 0x7944D8[i] */
inline int32_t &ButtonRecordCount() { return *reinterpret_cast<int32_t *>((reinterpret_cast<uintptr_t>(&::game::info::CTransportpriorityInfo::Instance()) + 0xCu)); }           /* 0x7944D4 */
inline int32_t &ButtonControl(int i) { return reinterpret_cast<int32_t *>(0x006618F4u)[i]; }       /* 0x6618F4[i]: control id */
inline int32_t &ButtonSelectedValue() { return ::game::InGameDialogState::Instance().transportSelection; }        /* 0xA30D98 */
inline int32_t &ButtonLastIndex(int i) { return ::game::InGameDialogState::Instance().transportSlots[i]; }     /* 0xA30DA0[i] */
inline uint8_t &ButtonsBusy() { return ::game::InGameDialogState::Instance().transportBusy; }                /* 0xA30D9C: 1 while refreshing */

} /* namespace */

/* 0x56CBB0 (cdecl, no arguments; ret 0): the body of RefreshTransportButtons. Loads the GUI engine (0xA32A0C); when there is
   none it returns at once. The reads of the globals are repeated where the listing repeats them. */
void CEcoSector::RefreshTransportButtons()
{
    if (!engine::IGuiEngine::Current())
        return;
    ButtonsBusy() = 1;
    engine::IGuiEngine::Current()->ResetRadioGroup(kTransportDialog, ButtonControl(0));
    for (int i = 0; i < kTransportButtons; ++i) {
        if (ButtonRecordIndex(i) > 0 && i < ButtonRecordCount()) {
            const int32_t control = ButtonControl(i);
            engine::IGuiEngine::Current()->SetImages(kTransportDialog, control,
                                                     ButtonRecord(ButtonRecordIndex(i)).image,
                                                     ButtonRecord(ButtonRecordIndex(i)).image2);
            /* the listing reads the record again for the tooltip call */
            const int32_t text  = ButtonRecord(ButtonRecordIndex(i)).text;
            const int32_t text2 = ButtonRecord(ButtonRecordIndex(i)).text2;
            engine::IGuiEngine::Current()->SetTooltipID(kTransportDialog, ButtonControl(i), text, text2);
            /* the store and the compare are inside the branch: the listing jumps past them when the button is skipped */
            ButtonLastIndex(i) = ButtonRecordIndex(i);
            if (ButtonRecordIndex(i) == ButtonSelectedValue())
                engine::IGuiEngine::Current()->SelectControl(kTransportDialog, ButtonControl(i), true);
        }
    }
    ButtonsBusy() = 0;
}

/* 0x56CCA0 (cdecl, no arguments; ret 0; see the header): the listing fills 0x22 dwords (34 of the 42 buttons) with -1 and clears the
   busy flag. The count is the listing's literal, kept as it is. */
void CEcoSector::ResetTransportButtonIndices()
{
    if (resources::CTextManager::Current() == nullptr)
        return;
    for (int i = 0; i < kLastIndexResetCount; ++i)
        ButtonLastIndex(i) = -1;
    ButtonsBusy() = 0;
}

/* 0x49CC40 */
void CEcoSector::GetSupplyPriorities(info::CGoodDistributionInfo *record)
{
    if (record)
        record->count = supplyPriority.BuildingsSuppliedWith(record->good, record->entries);
}

/* 0x49CC70 */
void CEcoSector::SetSupplyPriorities(const info::CGoodDistributionInfo *record)
{
    if (record)
        supplyPriority.SetPriorities(record->good, record->entries);
}

/* 0x49CC90: the original takes only the low byte of the change, sign-extended, though the command carries a word */
void CEcoSector::ChangeSupplyPriority(game::GoodKind good, game::BuildingKind building, int8_t change)
{
    supplyPriority.ChangePriority(good, building, change);
}

/* 0x49CCB0 */
void CEcoSector::GetTransportPriorities(info::CTransportpriorityInfo *record)
{
    if (record) {
        transportPriority.GoodsByPriority(record->goods);
        record->count = transportPriority.count;
    }
}

/* 0x49CCE0 */
void CEcoSector::ChangeTransportPriority(game::GoodKind good, int change)
{
    transportPriority.ChangePriority(good, change);
    RefreshTransportButtons();
}

}

using game::ecosector::CEcoSector;

void CC_THISCALL S4R_CEcoSector_GetSupplyPriorities(CEcoSector *self, game::info::CGoodDistributionInfo *record)
{
    self->GetSupplyPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_SetSupplyPriorities(CEcoSector *self, const game::info::CGoodDistributionInfo *record)
{
    self->SetSupplyPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_ChangeSupplyPriority(CEcoSector *self, game::GoodKind good, int building, int change)
{
    self->ChangeSupplyPriority(good, static_cast<game::BuildingKind>(building), static_cast<int8_t>(change));
}

void CC_THISCALL S4R_CEcoSector_GetTransportPriorities(CEcoSector *self, game::info::CTransportpriorityInfo *record)
{
    self->GetTransportPriorities(record);
}

void CC_THISCALL S4R_CEcoSector_ChangeTransportPriority(CEcoSector *self, game::GoodKind good, int change)
{
    self->ChangeTransportPriority(good, change);
}

/* 0x56CBB0 (cdecl, no arguments; ret 0): the hook of CEcoSector::RefreshTransportButtons */
void CC_CDECL S4R_CEcoSector_RefreshTransportButtons()
{
    CEcoSector::RefreshTransportButtons();
    S4R_NO_TAIL_JUMP();
}

/* 0x56CCA0 (cdecl, no arguments; ret 0): the hook of CEcoSector::ResetTransportButtonIndices */
void CC_CDECL S4R_CEcoSector_ResetTransportButtonIndices()
{
    CEcoSector::ResetTransportButtonIndices();
    S4R_NO_TAIL_JUMP();
}
