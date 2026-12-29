/* game/GuiRefreshRandomMapParameters.hpp - GUI refresh of the random map parameters dialog (the current dialog 0x7B774C; the state block
   of CStateMDRandomMapParameters at 0x7B8860). A free function: see GuiRefreshRandomMapParameters.cpp. */
#ifndef S4R_GUIREFRESHRANDOMMAPPARAMETERS_HPP
#define S4R_GUIREFRESHRANDOMMAPPARAMETERS_HPP

#include "game/LobbyScreenState.hpp"
#include "msvc6.h"

/* 0x5472F0 (cdecl, no arguments; ret 0): the add-on flags (bit 0 at 0xA15880) are set from the add-on objects (CAddOn and CMissionCD2,
   then CMissionCD3 when bit 0 is still clear). The flags go to the button flags of the state (0x7B7750) and the controls of the current
   dialog are set. Nothing else happens when the text manager does not exist (0xA32A3C). Otherwise the state block at 0x7B8860 is cleared
   and set up (the random seed is (rand() * 32767 + rand()) % 1000000), the nine entries are reset, the texts of the dialog are set, and
   the add-on controls are shown; the last call is 0x5478F0 (S4R_RefreshRandomMapParameterValues, GuiRefreshRandomMapValues.hpp). */
void CC_CDECL S4R_RefreshRandomMapParameters(void);

namespace GuiRefreshRandomMapParameters {

/* 0x00A15881 */
inline uint8_t &Byte15881() { return GAME_VAR(uint8_t, 0x00A15881u); }

} /* namespace GuiRefreshRandomMapParameters */

namespace GuiRefreshRandomMapParameters {

/* 0x00A171D0 */
inline uint8_t &Byte171D0() { return GAME_VAR(uint8_t, 0x00A171D0u); }

} /* namespace GuiRefreshRandomMapParameters */

namespace GuiRefreshRandomMapParameters {

/* 0x00A17290 */
inline uint8_t &Byte17290() { return GAME_VAR(uint8_t, 0x00A17290u); }

} /* namespace GuiRefreshRandomMapParameters */

namespace GuiRefreshRandomMapParameters {

/* 0x007B76EC */
inline uint8_t &Byte76EC() { return ::game::LobbyScreenState::Instance().byte76EC; }

} /* namespace GuiRefreshRandomMapParameters */

#endif
