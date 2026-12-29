/* config/CConfigVarFloat.hpp - a configuration variable that holds one float (vtable 0x604E34, 0xC bytes).
 *
 * GUESS: the name comes from its job. The vtable has no RTTI record in S4_Main.exe. ConfigSection::StoreFloat (0x595A30) builds it
 * with the valid byte 0, kind 3 (+5), count 1 (+6), and the value at +8. Its slots 0, 1, 7 and 8 are the functions named in
 * CConfigVar.hpp (0x599780, 0x599790, 0x5997B0, 0x5997A0). Rename when the real class is known.
 */
#ifndef S4R_CONFIG_CCONFIGVARFLOAT_HPP
#define S4R_CONFIG_CCONFIGVARFLOAT_HPP

#include <stdint.h>
#include <stddef.h>
#include "config/CConfigVar.hpp"

namespace config {

/* No constructor: see CConfigVarInt.hpp. */
class CConfigVarFloat final : public CConfigVar {
public:
    /* writes no field */
    CConfigVarFloat() : CConfigVar(KeepFields{}) {}
    int32_t IntValue() override;                                         /* 0x599780 */
    float FloatValue() override { return m_value; }                      /* 0x599790 */
    int32_t SetFromFloat(float value) override;                          /* 0x5997B0 */
    int32_t SetValue(int32_t value) override                             /* 0x5997A0 */
    {
        m_value = static_cast<float>(value);
        return value;
    }

    float m_value; /* +8: the float value (the same four bytes the slots 0x5997A0 and 0x5997B0 store) */
};

static_assert(sizeof(CConfigVarFloat) == 0xC, "CConfigVarFloat is 0xC bytes");
static_assert(offsetof(CConfigVarFloat, m_value) == 0x08, "CConfigVarFloat::m_value");

}

#endif
