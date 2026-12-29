/*
 * IEcoSectorRecordSlots.hpp - the virtual slots of the records in an EcoSectorStorage's list (six-slot tables of
 * EconomyAI.dll, such as 0x19816140 .. 0x19816250). The records keep the DLL's own tables: this class is only the view
 * through which the rebuild calls them, and nothing constructs or derives from it. All slots are thiscall; slots 0 and 1 pop
 * one argument, slots 2 to 5 none. The bool results are kept as the byte in al. What slots 2 to 5 do is not known beyond
 * their use in EcoSectorStorage::ScanRecordsFromCursor.
 */
#ifndef S4R_ENGINE_ECONOMYAI_IECOSECTORRECORDSLOTS_HPP
#define S4R_ENGINE_ECONOMYAI_IECOSECTORRECORDSLOTS_HPP

#include <stdint.h>

namespace engine::economyai {

class IEcoSectorRecordSlots {
public:
    virtual void *ScalarDeletingDestructor(uint32_t flags) = 0; /* slot 0 */
    virtual float IndexAsFloat(int32_t ignoredArgument) = 0;    /* slot 1 */
    virtual uint8_t Slot2() = 0;
    virtual void Slot3() = 0;
    virtual uint8_t Slot4() = 0;
    virtual uint8_t Slot5() = 0;
};

} /* namespace engine::economyai */

#endif
