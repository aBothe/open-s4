/* MapSettings.hpp - the settings block of the map settings dialog (0x40FAC0): 24 bytes, edited at 0x463B08 and kept at
 * 0x457188 once confirmed. Names follow the dialog's labels; the other dwords are not touched by the dialog. */
#ifndef S4E_MAINWINDOW_MAPSETTINGS_HPP
#define S4E_MAINWINDOW_MAPSETTINGS_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor::mainwindow {

struct MapSettings {
    /* bits of modeFlags */
    enum ModeFlag : uint32_t {
        ModeMapTypeB = 1,
        ModeCooperation = 2,
    };

    /* bits of options, one per check box */
    enum Option : uint32_t {
        OptionChangeableAtStart = 0x01,
        OptionChangeAlliancesAtStart = 0x02,
        OptionFixedPlayerCount = 0x04,
        OptionNoMapPreview = 0x08,
        OptionEconomyMode = 0x10,
        OptionUnlabelled = 0x20,
        OptionAddOnFlag = 0x40,
        OptionNoFreeSettleMode = 0x80,
    };

    uint32_t modeFlags;    /* 0x00 */
    uint32_t unknown0x04;
    int32_t stackAmount;   /* 0x08: selection + 1 of combo box 0x4E9 */
    uint32_t unknown0x0C;
    uint32_t unknown0x10;
    uint32_t options;      /* 0x14 */
};

static_assert(offsetof(MapSettings, options) == 0x14, "MapSettings::options");
static_assert(sizeof(MapSettings) == 0x18, "MapSettings size");

} // namespace editor::mainwindow

#endif
