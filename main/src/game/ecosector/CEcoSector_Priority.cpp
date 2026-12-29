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

constexpr TransportButtonRecord kButtonRecords[43] = { /* one per material kind */
    {0, 0, 0, 0, 411},
    {496, 497, 1610, 1611, 410},
    {494, 495, 1612, 1613, 409},
    {492, 493, 1614, 1615, 436},
    {407, 394, 1616, 1617, 435},
    {490, 491, 1618, 1619, 433},
    {488, 489, 1620, 1621, 445},
    {402, 388, 1662, 1663, 432},
    {486, 487, 1622, 1623, 430},
    {484, 485, 1624, 1625, 420},
    {480, 481, 1626, 1627, 428},
    {478, 479, 1632, 1633, 427},
    {476, 477, 1634, 1635, 426},
    {474, 475, 1636, 1637, 444},
    {386, 387, 1640, 1641, 425},
    {472, 473, 1638, 1639, 424},
    {470, 471, 1642, 1643, 423},
    {468, 469, 1664, 1665, 443},
    {400, 397, 1644, 1645, 422},
    {466, 467, 1646, 1647, 434},
    {498, 499, 1650, 1651, 408},
    {464, 465, 1648, 1649, 442},
    {403, 393, 1652, 1653, 413},
    {462, 463, 1654, 1655, 421},
    {460, 461, 1656, 1657, 441},
    {401, 389, 1658, 1659, 419},
    {458, 459, 1660, 1661, 440},
    {399, 396, 1630, 1631, 439},
    {405, 391, 1666, 1667, 438},
    {398, 390, 1668, 1669, 418},
    {456, 457, 1670, 1671, 437},
    {406, 392, 1672, 1673, 431},
    {404, 395, 1674, 1675, 417},
    {454, 455, 1676, 1677, 414},
    {452, 453, 1678, 1679, 416},
    {450, 451, 1680, 1681, 415},
    {448, 449, 1682, 1683, 412},
    {446, 447, 1684, 1685, 533},
    {535, 534, 271, 272, 539},
    {541, 540, 274, 275, 536},
    {538, 537, 269, 270, 542},
    {544, 543, 276, 277, 545},
    {547, 546, 278, 279, 1},
};
/* 0x6618F4: the control id of each button; the loop runs to 42, the words behind the 34 ids are the exe's next data */
constexpr int32_t kButtonControls[42] = {
    1671, 1672, 1673, 1674, 1675, 1676, 1677, 1678,
    1679, 1680, 1686, 1695, 1694, 1681, 1682, 1683,
    1684, 1685, 1690, 1689, 1688, 1687, 1698, 1697,
    1696, 1691, 1692, 1693, 1704, 1705, 1706, 1707,
    1708, 1709, 3, 6, 7, 11, 10, 76,
    78, 13,
};
inline const TransportButtonRecord &ButtonRecord(int32_t index) { return kButtonRecords[index]; }
inline int32_t &ButtonRecordIndex(int i) { return reinterpret_cast<int32_t *>((reinterpret_cast<uintptr_t>(&::game::info::CTransportpriorityInfo::Instance()) + 0x10u))[i]; }     /* 0x7944D8[i] */
inline int32_t &ButtonRecordCount() { return *reinterpret_cast<int32_t *>((reinterpret_cast<uintptr_t>(&::game::info::CTransportpriorityInfo::Instance()) + 0xCu)); }           /* 0x7944D4 */
inline int32_t ButtonControl(int i) { return kButtonControls[i]; }                                   /* 0x6618F4[i]: control id */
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
