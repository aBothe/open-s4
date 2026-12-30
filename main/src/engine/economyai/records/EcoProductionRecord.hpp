/*
 * EcoProductionRecord.hpp - one row of the production table of EconomyAI.dll (image base 0x19800000). The rows are
 * EcoProductionTable's (0x198182C8 in the DLL), 60 bytes each, and row 0 is not searched (the searches start at row 1). AddRecord writes the 15 arguments
 * of 0x19809AC0 into the row in order: field 0 is the first argument, field N is argument N + 1.
 * Names are guesses from the readers (0x19809BB0, 0x19809C30, 0x19809C00); fields no ported function reads are unknownNN.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPRODUCTIONRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPRODUCTIONRECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::economyai {

struct EcoProductionRecord {
    int32_t kind;          /* +0x00: first argument of AddRecord; the row of the index table (5 writes rows 0..4) */
    int32_t productId;     /* +0x04: second argument; the searches return it, and 0 ends the chain of rows */
    int32_t unknown08;     /* +0x08 */
    int32_t unknown0C;     /* +0x0C */
    int32_t unknown10;     /* +0x10 */
    int32_t unknown14;     /* +0x14 */
    int32_t unknown18;     /* +0x18 */
    int32_t unknown1C;     /* +0x1C */
    int32_t matchKey;      /* +0x20: compared by FindNthProductIdByMatchKey (guess) */
    int32_t unknown24;     /* +0x24 */
    int32_t searchKey;     /* +0x28: compared by FindProductIdBySearchKey (guess) */
    int32_t unknown2C;     /* +0x2C */
    int32_t unknown30;     /* +0x30 */
    int32_t unknown34;     /* +0x34 */
    int32_t unknown38;     /* +0x38 */
};

static_assert(sizeof(EcoProductionRecord) == 0x3C, "EcoProductionRecord size");
static_assert(offsetof(EcoProductionRecord, kind) == 0x00, "EcoProductionRecord::kind");
static_assert(offsetof(EcoProductionRecord, productId) == 0x04, "EcoProductionRecord::productId");
static_assert(offsetof(EcoProductionRecord, matchKey) == 0x20, "EcoProductionRecord::matchKey");
static_assert(offsetof(EcoProductionRecord, searchKey) == 0x28, "EcoProductionRecord::searchKey");

} /* namespace engine::economyai */

#endif
