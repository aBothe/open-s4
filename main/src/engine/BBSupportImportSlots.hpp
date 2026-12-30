/* BBSupportImportSlots.hpp - the 26 imports of S4_Main.exe from BB_Support.dll and the one of GfxEngine.dll */
#ifndef S4R_ENGINE_BBSUPPORTIMPORTSLOTS_HPP
#define S4R_ENGINE_BBSUPPORTIMPORTSLOTS_HPP

namespace engine {

class BBSupportImportSlots {
public:
    /* from DllMain, before the game runs: for the exe and for GfxEngine.dll, when the launcher has removed the module's
       import of BB_Support.dll, its import slots are filled here; otherwise they stay as the loader bound them */
    static void InstallIfRequested();
};

} /* namespace engine */

#endif
