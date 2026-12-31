/* MapSettingsControl.hpp - control ids of dialogs 129 and 270 ("Karteneinstellungen" in LngSat01.dll). */
#pragma once

namespace editor {

enum MapSettingsControl : int {
    AddOnFlag = 0x533,        /* dialog 270 only */
    NoFreeSettleMode = 0x534, /* dialog 270 only */
    MapTypeA = 0x4E7,
    MapTypeB = 0x4E8,
    StackAmount = 0x4E9,
    ConflictMode = 0x53A,
    CooperationMode = 0x53B,
    EconomyMode = 0x53C,
    UnlabelledOption = 0x53D, /* in neither dialog of LngSat01.dll */
    ChangeAlliancesAtStart = 0x53E,
    NoMapPreview = 0x53F,
    FixedPlayerCount = 0x540,
    ChangeableAtStart = 0x541,
};

} // namespace editor
