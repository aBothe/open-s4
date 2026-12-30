/* resources/logos/LogoPalette.hpp - the 256 colours of a logo as four planes (RTComp.dll keeps four pointers) */
#ifndef S4R_LOGO_PALETTE_HPP
#define S4R_LOGO_PALETTE_HPP

#include "resources/logos/ColorQuad.hpp"

namespace resources::logos {

class LogoPalette final {
public:
    static constexpr int32_t kColorCount = 256;

    uint8_t Red(int32_t entry) const { return m_planes[0][entry]; }
    uint8_t Green(int32_t entry) const { return m_planes[1][entry]; }
    uint8_t Blue(int32_t entry) const { return m_planes[2][entry]; }
    uint8_t Alpha(int32_t entry) const { return m_planes[3][entry]; }

    void SetEntry(int32_t entry, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
    void MakeOpaque(); /* every alpha 0xFF */

    /* 0x10003DF0, 0x10003EA0 and 0x10003F30: puts the transparent colour first, then clears the entries 1 and 2 and moves
       the colours up. Returns the entry the transparent colour was swapped from, 0 if it was not swapped. */
    uint8_t ReserveFirstEntries();

private:
    bool IsTransparent(int32_t entry) const;
    void MoveUp(int32_t first); /* the entries first to 254 move up by one */
    void Clear(int32_t entry) { SetEntry(entry, 0, 0, 0, 0); }

    uint8_t m_planes[4][kColorCount] = {};
};

}

#endif
