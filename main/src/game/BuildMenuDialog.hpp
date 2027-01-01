/* game/BuildMenuDialog.hpp - BuildMenuDialog: the GUI dialog ids of the five build menus of the side panel. The names say what the
   buildings of each menu have in common. */
#pragma once

#include <stdint.h>

namespace game {

enum class BuildMenuDialog : int32_t {
    Basic     = 0x09, /* wood, stone and residences */
    Metal     = 0x0A, /* the other mines, smelters and smiths */
    Food      = 0x0B,
    Transport = 0x0C, /* storage, trade, ships and temples */
    Military  = 0x0D,
};

/* the number the GUI engine takes */
constexpr int32_t DialogId(BuildMenuDialog dialog)
{
    return static_cast<int32_t>(dialog);
}

constexpr bool IsBuildMenu(int32_t dialog)
{
    return dialog >= DialogId(BuildMenuDialog::Basic) && dialog <= DialogId(BuildMenuDialog::Military);
}

}
