/* ContourControl.hpp - control ids of dialog 140 ("Hoehenlinien fraktalisieren" in LngSat01.dll). */
#pragma once

namespace editor {

enum ContourControl : int {
    HeightDifferenceLow = 0x4EE,
    HeightDifferenceMedium = 0x4EF,
    HeightDifferenceHigh = 0x4F0,
    PeakCountLow = 0x4F1,
    PeakCountMedium = 0x4F2,
    PeakCountHigh = 0x4F3,
    MountainMode = 0x4F6,
    MultipleToolWidths = 0x4F7,
    ToolWidthPoint = 0x4F8,
    ToolWidthSmall = 0x4F9,
    ToolWidthMedium = 0x4FA,
    ToolWidthWide = 0x4FB,
    ToolWidthVeryWide = 0x4FC,
};

} // namespace editor
