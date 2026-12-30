/* resources/logos/LogoImage.hpp - one logo while it is compiled (RTComp.dll's 0x2C byte structure: four channel planes,
 * the indexed image and the bounding box of the shape)
 *
 * The planes hold blue, green, red for an RGB file but red, green, blue for a palette file (bug of the original kept:
 * a palette logo comes out with red and blue exchanged). The fourth plane is never written and stays 0. The indexed image
 * is 20 x 20 and, after AddBorder, 22 x 22. The planes exist only for a 20 x 20 file.
 *
 * Bug of the original not reproduced: the DLL frees the planes of the previous logo a second time when a later logo is
 * not 20 x 20. */
#ifndef S4R_LOGO_IMAGE_HPP
#define S4R_LOGO_IMAGE_HPP

#include "resources/logos/ColorQuad.hpp"
#include "resources/logos/LogoError.hpp"

namespace resources::logos {

class LogoImage final {
public:
    static constexpr int32_t kSize = 20;
    static constexpr int32_t kBorderedSize = kSize + 2;
    static constexpr int32_t kPixelCount = kSize * kSize;
    static constexpr uint32_t kEncodedCapacity = 2 * kBorderedSize * kBorderedSize + 4;

    LogoError Load(const char *fileName); /* 0x10003710 */

    void ReduceColors();                             /* 0x10003CB0 */
    ColorQuad PixelColor(int32_t pixel) const;
    void SetIndex(int32_t pixel, uint8_t index) { m_indices[pixel] = index; }
    void MoveTransparentIndex(uint8_t paletteEntry); /* 0x10003D90, 0x10003F00 and 0x10003F90 */
    void CenterShape();                              /* 0x10003FC0 */
    void AddBorder();                                /* 0x100040B0 */

    /* 0x100044A0: the runs of the indices 0 and 1 become {index, count}; returns the length. The DLL allocates only
       width * height + 1 bytes, which the output can exceed (bug of the original; the capacity here is enough). */
    uint32_t Encode(uint8_t (&encoded)[kEncodedCapacity]) const;

    uint16_t Width() const { return m_width; }
    uint16_t Height() const { return m_height; }

private:
    void FindShape(); /* 0x10003BB0 */

    uint16_t m_width = 0;
    uint16_t m_height = 0;
    int32_t  m_left = 0;
    int32_t  m_top = 0;
    int32_t  m_right = 0;
    int32_t  m_bottom = 0;
    uint8_t  m_planes[4][kPixelCount] = {};
    uint8_t  m_indices[kBorderedSize * kBorderedSize + 1] = {};
};

}

#endif
