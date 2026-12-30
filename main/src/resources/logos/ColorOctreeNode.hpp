/* resources/logos/ColorOctreeNode.hpp - a node of ColorOctree (RTComp.dll, 0x6C bytes, constructor 0x10001840) */
#ifndef S4R_COLOR_OCTREE_NODE_HPP
#define S4R_COLOR_OCTREE_NODE_HPP

#include "msvc6.h"

namespace resources::logos {

struct ColorOctreeNode {
    static constexpr int32_t kChildCount = 16; /* one bit of each of the four channels */

    int32_t          level;
    bool             isLeaf;
    bool             isReducible; /* in the list of its level */
    uint32_t         pixelCount;
    uint32_t         channelSum[4];
    uint32_t         paletteIndex;
    int32_t          childCount;
    ColorOctreeNode *children[kChildCount];
    ColorOctreeNode *next;
    ColorOctreeNode *previous;
};

}

#endif
