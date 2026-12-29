/* config/CConfigVarInt.hpp - a configuration variable that holds one int (vtable 0x604E0C, 0xC bytes).
 *
 * GUESS: the name comes from its job. The vtable has no RTTI record in S4_Main.exe. ConfigSection::StoreInt (0x595920) builds it
 * with the valid byte 0, kind 1 (+5), count 1 (+6), and the value at +8. Its slots 0, 1, 7 and 8 are the functions named in
 * CConfigVar.hpp (0x599700, 0x599710, 0x599730, 0x599720). Rename when the real class is known.
 */
#ifndef S4R_CONFIG_CCONFIGVARINT_HPP
#define S4R_CONFIG_CCONFIGVARINT_HPP

#include <stdint.h>
#include <stddef.h>
#include "config/CConfigVar.hpp"

namespace config {

/* No constructor: the objects are made by util::NewBytes and their fields are set by the caller (the base constructor would
 * register the variable). */
class CConfigVarInt final : public CConfigVar {
public:
    /* writes no field */
    CConfigVarInt() : CConfigVar(KeepFields{}) {}
    int32_t IntValue() override { return m_value; }                     /* 0x599700 */
    float FloatValue() override { return static_cast<float>(m_value); } /* 0x599710 */
    int32_t SetFromFloat(float value) override;                          /* 0x599730 */
    int32_t SetValue(int32_t value) override                             /* 0x599720 */
    {
        m_value = value;
        return value;
    }

    int32_t m_value; /* +8: the int value (the cell the slots 0x599700 .. 0x599730 read and write) */
};

static_assert(sizeof(CConfigVarInt) == 0xC, "CConfigVarInt is 0xC bytes");
static_assert(offsetof(CConfigVarInt, m_value) == 0x08, "CConfigVarInt::m_value");

}

#endif
