/* resources/logos/ShadeTable.hpp - a logo palette in one pixel format with its darkened copies (RTComp.dll's 0x1005
 * byte object, constructor 0x10001B90)
 *
 * A graded table holds the colour and its shades by 0.85, 0.7 and 0.45; its four banks are written (1.p44, 1.p45, 1.p46).
 * A halved table holds the colour and its half; only these two banks are written (1.p24, 1.p25, 1.p26). */
#ifndef S4R_SHADE_TABLE_HPP
#define S4R_SHADE_TABLE_HPP

#include "resources/logos/LogoPalette.hpp"
#include "resources/logos/OutputFile.hpp"
#include "resources/logos/ShadeFormat.hpp"

namespace resources::logos {

class ShadeTable final {
public:
    ShadeTable(ShadeFormat format, bool isHalved) : m_format(format), m_isHalved(isHalved) {}

    void Build(const LogoPalette &palette); /* 0x10001BD0 */

    /* 0x100023B0: writes the banks; with an index file the current offset goes there and advances past the table */
    void Write(OutputFile &tableFile, OutputFile *indexFile, uint32_t &offset) const;

private:
    static constexpr int32_t kBankCount = 4;
    static constexpr int32_t kSlotCount = 2; /* the DLL's tables hold two palettes; only the first is used */

    uint16_t Pack(int32_t alpha, int32_t red, int32_t green, int32_t blue) const;

    ShadeFormat m_format;
    bool        m_isHalved;
    uint16_t    m_banks[kBankCount][kSlotCount][LogoPalette::kColorCount] = {};
};

}

#endif
