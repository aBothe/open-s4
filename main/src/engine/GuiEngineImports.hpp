/* GuiEngineImports.hpp - the 34 functions S4_Main.exe imports from GuiEngine2.dll, on the rebuilt ones */
#ifndef S4R_GUIENGINEIMPORTS_HPP
#define S4R_GUIENGINEIMPORTS_HPP

namespace engine {

class GuiEngineImports {
public:
    /* from DllMain, before the game runs: when the launcher has removed the import of GuiEngine2.dll, the game's import
       slots are filled here (the rebuilt code calls the functions directly; an original of the exe that runs with
       S4REBUILD_SKIP goes through the slots); otherwise nothing happens */
    static void InstallIfRequested();
};

} /* namespace engine */

#endif
