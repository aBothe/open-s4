/* BuildMenuDialog.hpp - the dialogs of the game's build menus, one per tab of the build panel (sub-panels of the record type
 * 28) */
#pragma once

#include "engine/GuiDialog.hpp"

namespace game::BuildMenuDialog {

inline constexpr engine::GuiDialog Basic = engine::GuiDialog::Dialog09;     /* the woodcutter's menu, open at the start */
inline constexpr engine::GuiDialog Metal = engine::GuiDialog::Dialog0A;     /* mines and smelters */
inline constexpr engine::GuiDialog Food = engine::GuiDialog::Dialog0B;
inline constexpr engine::GuiDialog Transport = engine::GuiDialog::Dialog0C; /* with storage */
inline constexpr engine::GuiDialog Military = engine::GuiDialog::Dialog0D;

constexpr bool Contains(engine::GuiDialog dialog)
{
    return dialog >= Basic && dialog <= Military;
}

} /* namespace game::BuildMenuDialog */
