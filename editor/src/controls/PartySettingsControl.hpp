/* PartySettingsControl.hpp - control ids of dialog 127 ("Parteieneinstellungen" in LngSat01.dll). */
#pragma once

namespace editor {

enum PartySettingsControl : int {
    PartySpin = 0x4DB,
    Race = 0x4DC,
    OpenedPosition = 0x4DD, /* guess: a button that puts the position the dialog was opened with into StartX, StartY */
    NewParty = 0x4DE,
    DeleteParty = 0x4DF,
    PartyNumber = 0x4E0,
    StartX = 0x4E1,
    StartY = 0x4E2,
    ComputerPlayerName = 0x4E3,
    PlayedBy = 0x4E4,
    Team = 0x4E5,
    TeamSpin = 0x4E6,
    ConstellationNumber = 0x4E7,
    ConstellationSpin = 0x4E8,
    NewConstellation = 0x4E9,
    DeleteConstellation = 0x4EA,
    ConstellationName = 0x4EC,
    DeactivatePlayer = 0x4F9,
};

} // namespace editor
