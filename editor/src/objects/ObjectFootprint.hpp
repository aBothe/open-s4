/* ObjectFootprint.hpp - the 3x3 footprint of a record as the editor's functions hold it: nine int32 values, read from the
 * nine bytes of ObjectRecord::footprint (0x415580) and written back as bytes (0x415650).
 *
 * Layout (from the listings): values[3 * column + row] holds the record byte footprint[3 * row + column]. The sums of a
 * row (RowSum) decide whether a footprint fits a kind (FitsKind). Names are guesses; the arithmetic is the original's. */
#ifndef EDITOR_OBJECTS_OBJECTFOOTPRINT_HPP
#define EDITOR_OBJECTS_OBJECTFOOTPRINT_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace objects {

class ObjectFootprint {
public:
    /* The default for a record that holds no footprint (0x415580 with a zero placed byte): {1, 0, 0, ...}. */
    void SetDefault();

    /* Reads the nine bytes of a record's footprint: values[3 * column + row] = bytes[3 * row + column]. */
    void LoadBytes(const uint8_t *bytes);

    /* Writes the low byte of each value back: bytes[3 * row + column] = (uint8_t)values[3 * column + row]. */
    void StoreBytes(uint8_t *bytes) const;

    /* Sum of the three values of a row (guess: a row of the footprint). */
    int32_t RowSum(uint32_t row) const;

    /* 0x4156C0 (stdcall, two arguments: the footprint, the kind; ret 8; returns 1 or 0 in eax). Kinds 46, 47 and 48
     * accept a footprint whose third row is empty and whose first two row sums stay within 1/2, 3/3 and 4/5. Other
     * kinds are refused. The bounds are the original's comparisons (signed). */
    static bool FitsKind(const ObjectFootprint *footprint, int32_t kind);

    int32_t values[9];
};

static_assert(sizeof(ObjectFootprint) == 36, "nine int32 values");

/* 0x4156C0 hook entry of ObjectFootprint::FitsKind (stdcall, ret 8). */
int32_t CC_STDCALL S4R_ObjectFootprint_FitsKind(const ObjectFootprint *footprint, int32_t kind);

} // namespace objects
} // namespace editor

#endif
