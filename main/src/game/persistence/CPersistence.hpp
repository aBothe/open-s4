/* game/persistence/CPersistence.hpp - the base of the persistent objects (RTTI CPersistence): two virtual
   slots, the class stamp and the save; no destructor slot and no fields. CEcoSector and CBuildingSupplyPriority derive
   from it. */
#ifndef S4R_CPERSISTENCE_HPP
#define S4R_CPERSISTENCE_HPP

#include "msvc6.h"
#include "io/stream/TextWriter.hpp"

namespace game::persistence {

class CPersistence {
public:
    /* slot 0 (0x40C510 in the base): the id the persistence registry knows the class by */
    virtual uint32_t StampValue() const = 0;
    /* slot 1 (pure in the base) */
    virtual void Save(io::stream::TextWriter &stream) = 0;

    /* the start of a saved record: the class stamp between two spaces (ObjectBase::WriteStamp does the same) */
    void WriteStamp(io::stream::TextWriter &stream) const
    {
        const uint32_t value = StampValue();
        stream << ' ';
        stream << static_cast<unsigned>(value);
        stream << ' ';
    }
};

static_assert(sizeof(CPersistence) == 4, "CPersistence is its vptr only");

}


#endif
