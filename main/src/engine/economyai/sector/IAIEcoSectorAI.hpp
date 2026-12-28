/*
 * IAIEcoSectorAI.hpp - the export of EconomyAI.dll that creates an eco sector AI object (0x19814130, decorated
 * ?CreateEcoSectorAI@IAIEcoSectorAI@@SGPAV1@PAVIAIEcoManager@@@Z). The class name comes from the export name; the manager
 * type is a guess (IAIEcoManager). The manager's slots 83, 32 and 34 (virtual calls, stdcall with the manager) supply the
 * three values that the object is initialised with.
 */
#ifndef S4R_ENGINE_ECONOMYAI_SECTOR_IAIECOSECTORAI_HPP
#define S4R_ENGINE_ECONOMYAI_SECTOR_IAIECOSECTORAI_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorAiObject.hpp"

namespace engine::economyai {

class IAIEcoSectorAI {
public:
    /* 0x19814130 (stdcall, one argument: the manager; ret 4; returns the new object or 0): the manager's slots 83, 32 and 34
     * are called in that order; the object (0x24 bytes) is initialised with the manager and the three results. The
     * exception frame of the original only cleans up a failed construction and is not reproduced. */
    static EcoSectorAiObject *CreateEcoSectorAI(void *manager);
};

/* hook thunk (defined in IAIEcoSectorAI.cpp) */
EcoSectorAiObject *CC_STDCALL S4R_IAIEcoSectorAI_CreateEcoSectorAI(void *manager);

} /* namespace engine::economyai */

#endif
