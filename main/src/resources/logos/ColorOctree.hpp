/* resources/logos/ColorOctree.hpp - the octree colour quantizer of RTComp.dll (0x50 bytes, constructor 0x10001000),
 * with sixteen children a node as it covers four channels */
#ifndef S4R_COLOR_OCTREE_HPP
#define S4R_COLOR_OCTREE_HPP

#include "resources/logos/ColorOctreeNode.hpp"
#include "resources/logos/ColorQuad.hpp"
#include "resources/logos/LogoPalette.hpp"

namespace resources::logos {

class ColorOctree final {
public:
    static constexpr int32_t kMaximumColors = 253; /* 256 less the three reserved entries */

    ColorOctree();                          /* 0x10001050 */
    ~ColorOctree();                         /* 0x10001020 */
    ColorOctree(const ColorOctree &) = delete;
    ColorOctree &operator=(const ColorOctree &) = delete;

    void Add(const ColorQuad &color);
    void Reduce();                          /* 0x10001170: to kMaximumColors */
    void FillPalette(LogoPalette &palette); /* 0x10001220: channels 0 and 2 are exchanged */
    uint8_t IndexOf(const ColorQuad &color) const; /* 0x10001720; valid after FillPalette */

private:
    static constexpr int32_t kDepth = 16;

    ColorOctreeNode *CreateNode(int32_t level);             /* 0x10001460 */
    void Add(ColorOctreeNode &node, const ColorQuad &color); /* 0x100013A0 */
    void Delete(ColorOctreeNode *node);                     /* 0x100014E0 */
    void MakeReducible(ColorOctreeNode &node);              /* 0x10001540 */
    ColorOctreeNode &TakeReducible();                       /* 0x100015F0 */
    void ReduceOne();                                       /* 0x10001580 */
    void CollectColors(ColorOctreeNode *node, ColorQuad (&colors)[kMaximumColors], int32_t &count); /* 0x100016A0 */
    static int32_t ChildIndex(const ColorOctreeNode &node, const ColorQuad &color); /* 0x10001A00 */

    int32_t          m_leafLevel = kDepth;
    int32_t          m_leafCount = 0;
    ColorOctreeNode *m_root = nullptr;
    ColorOctreeNode *m_reducible[kDepth] = {};
};

}

#endif
