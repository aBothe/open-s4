/*
 * EcoCellEntry.hpp - the 16-byte element of the cell vectors of EcoSectorStorage. The class name is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCELLENTRY_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCELLENTRY_HPP

#include <stdint.h>

namespace engine::economyai {

class EcoCellEntry {
public:
    uint32_t key2C;       /* +0x00: the record's key2C */
    uint32_t key30;       /* +0x04: the record's key30 */
    uint32_t slotKey;     /* +0x08: the record's key54, or the key of a slot */
    uint32_t packedPoint; /* +0x0C: low 16 bits x, high 16 bits y */
};

static_assert(sizeof(EcoCellEntry) == 0x10, "EcoCellEntry size");

} /* namespace engine::economyai */

#endif
