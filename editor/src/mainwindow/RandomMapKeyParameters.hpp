/* RandomMapKeyParameters.hpp - the random map settings record of S4Editor.exe (0x463B48, 0xB8 bytes), shared by the
 * random map dialog (265, 0x407220) and the key text (0x4070A0). Field names follow the dialog's labels; bytes that the
 * ported functions do not touch are unknown. */
#ifndef S4E_MAINWINDOW_RANDOMMAPKEYPARAMETERS_HPP
#define S4E_MAINWINDOW_RANDOMMAPKEYPARAMETERS_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor::mainwindow {

struct RandomMapKeyParameters {
    uint32_t unknown0x00;
    int32_t seed;              /* 0x04: edit 0x3F4, at most 999999 */
    int32_t mapWidth;          /* 0x08 */
    int32_t landMassPercent;   /* 0x0C: (selection + 1) * 10 of combo box 0x546 */
    int32_t resources;         /* 0x10: (selection + 1) * 5 of combo box 0x548 */
    int32_t mirrorCode;        /* 0x14: mirroring - 1, set by the key text function for 1 to 4 */
    int32_t mirroring;         /* 0x18: selection + 1 of combo box 0x547 */
    uint32_t unknown0x1C;
    int32_t slotCount;         /* 0x20 */
    uint8_t landscapeOnly;     /* 0x24: check box 0x54A */
    uint8_t unknown0x25[0xB8 - 0x25];
};

static_assert(offsetof(RandomMapKeyParameters, mirroring) == 0x18, "RandomMapKeyParameters::mirroring");
static_assert(offsetof(RandomMapKeyParameters, landscapeOnly) == 0x24, "RandomMapKeyParameters::landscapeOnly");
static_assert(sizeof(RandomMapKeyParameters) == 0xB8, "RandomMapKeyParameters size");

} // namespace editor::mainwindow

#endif
