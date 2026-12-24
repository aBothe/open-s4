/* GuiEngineHooks.hpp - installs the rebuilt functions of GuiEngine2.dll over their original entries. */
#ifndef S4R_GUI_GUIENGINEHOOKS_HPP
#define S4R_GUI_GUIENGINEHOOKS_HPP

/* writes the hooks of GuiEngine2.dll (image base 0x18800000) through engine::InstallDllHooks */
void S4R_InstallGuiEngineHooks();

#endif
