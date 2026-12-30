/* BBSupportImportSlots.hpp - the import of GfxEngine.dll from BB_Support.dll */
#ifndef S4R_ENGINE_BBSUPPORTIMPORTSLOTS_HPP
#define S4R_ENGINE_BBSUPPORTIMPORTSLOTS_HPP

namespace engine {

class BBSupportImportSlots {
public:
    /* before the game runs: the trace print slot of GfxEngine.dll (0x18C31000) gets the rebuilt function */
    static void Install();
};

} /* namespace engine */

#endif
