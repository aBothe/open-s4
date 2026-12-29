/* game/simulation/IFutureEvents.hpp - the primary interface of CFutureEvents (vtable 0x5D71A8, six slots): see
 * CFutureEvents.hpp. Slots 0 and 1 (Load 0x4A4C50, Save 0x4A4D20; ret 8) are those of io::ISaveChunkObject. */
#ifndef S4R_IFUTUREEVENTS_HPP
#define S4R_IFUTUREEVENTS_HPP

#include "FutureEventKind.hpp"
#include "io/ISaveChunkObject.hpp"
#include <stdint.h>

namespace game::simulation {

class IFutureEvents : public io::ISaveChunkObject {
public:
    virtual void DeleteSubobjectAt4() = 0; /* slot 2, 0x4A48E0 (ret 0) */
    /* slot 3, 0x4A4A00 (ret 0x14) */
    virtual bool Schedule(FutureEventKind kind, uint32_t delay, uint32_t objectId, uint32_t firstValue, uint32_t secondValue) = 0;
    virtual void Sweep() = 0;                             /* slot 4, 0x4A4A90 (ret 0) */
    virtual int32_t ReturnZeroSlot7(int32_t unused) = 0;  /* slot 5, 0x4A4D70 (ret 4) */
};

} /* namespace game::simulation */

#endif
