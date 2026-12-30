/* resources/logos/ColorOctree.cpp - see ColorOctree.hpp. */
#include "resources/logos/ColorOctree.hpp"

namespace resources::logos {

ColorOctree::ColorOctree()
{
    m_root = CreateNode(0);
}

ColorOctree::~ColorOctree()
{
    Delete(m_root);
}

ColorOctreeNode *ColorOctree::CreateNode(int32_t level)
{
    const bool isLeaf = level >= m_leafLevel;
    if (isLeaf)
        m_leafCount++;
    ColorOctreeNode *node = new ColorOctreeNode;
    __builtin_memset(node, 0, sizeof(*node));
    node->level = level;
    node->isLeaf = isLeaf;
    return node;
}

/* one bit of each channel, from bit 15 at the top level: the upper eight levels always take child 0 */
int32_t ColorOctree::ChildIndex(const ColorOctreeNode &node, const ColorQuad &color)
{
    const int bit = kDepth - 1 - node.level;
    int32_t index = 0;
    for (int channel = 0; channel < 4; channel++)
        index = (index << 1) | ((color.channel[channel] >> bit) & 1);
    return index;
}

void ColorOctree::Add(const ColorQuad &color)
{
    Add(*m_root, color);
}

void ColorOctree::Add(ColorOctreeNode &node, const ColorQuad &color)
{
    for (int channel = 0; channel < 4; channel++)
        node.channelSum[channel] += color.channel[channel];
    node.pixelCount++;
    if (node.isLeaf || node.level >= m_leafLevel)
        return;
    const int32_t index = ChildIndex(node, color);
    ColorOctreeNode *child = node.children[index];
    if (child == nullptr) {
        child = CreateNode(node.level + 1);
        node.children[index] = child;
        node.childCount++;
    }
    if (node.childCount > 1 && !node.isReducible)
        MakeReducible(node);
    Add(*child, color);
}

void ColorOctree::Delete(ColorOctreeNode *node)
{
    if (node == nullptr)
        return;
    if (node->isLeaf) {
        m_leafCount--;
    } else {
        for (ColorOctreeNode *&child : node->children) {
            if (child == nullptr)
                continue;
            Delete(child);
            child = nullptr;
            node->childCount--;
        }
    }
    delete node;
}

void ColorOctree::MakeReducible(ColorOctreeNode &node)
{
    ColorOctreeNode *head = m_reducible[node.level];
    node.next = head;
    if (head != nullptr)
        head->previous = &node;
    m_reducible[node.level] = &node;
    node.isReducible = true;
}

/* the node of the fewest pixels on the deepest level that has one; the first of equals */
ColorOctreeNode &ColorOctree::TakeReducible()
{
    int32_t level = m_leafLevel - 1;
    while (m_reducible[level] == nullptr)
        level--;
    ColorOctreeNode *smallest = nullptr;
    for (ColorOctreeNode *node = m_reducible[level]; node != nullptr; node = node->next)
        if (smallest == nullptr || node->pixelCount < smallest->pixelCount)
            smallest = node;

    if (smallest->previous == nullptr)
        m_reducible[level] = smallest->next;
    else
        smallest->previous->next = smallest->next;
    if (smallest->next != nullptr)
        smallest->next->previous = smallest->previous;
    smallest->next = nullptr;
    smallest->previous = nullptr;
    smallest->isReducible = false;
    return *smallest;
}

void ColorOctree::ReduceOne()
{
    ColorOctreeNode &node = TakeReducible();
    for (ColorOctreeNode *&child : node.children) {
        if (child == nullptr)
            continue;
        Delete(child);
        child = nullptr;
        node.childCount--;
    }
    node.isLeaf = true;
    m_leafCount++;
    if (node.level < m_leafLevel - 1)
        m_leafLevel = node.level + 1;
}

void ColorOctree::Reduce()
{
    while (m_leafCount > kMaximumColors)
        ReduceOne();
}

void ColorOctree::CollectColors(ColorOctreeNode *node, ColorQuad (&colors)[kMaximumColors], int32_t &count)
{
    if (node == nullptr)
        return;
    if (!node->isLeaf && node->level != m_leafLevel) {
        for (ColorOctreeNode *child : node->children)
            CollectColors(child, colors, count);
        return;
    }
    for (int channel = 0; channel < 4; channel++)
        colors[count].channel[channel] = static_cast<uint8_t>(node->channelSum[channel] / node->pixelCount);
    node->paletteIndex = static_cast<uint32_t>(count);
    count++;
}

void ColorOctree::FillPalette(LogoPalette &palette)
{
    ColorQuad colors[kMaximumColors] = {};
    int32_t count = 0;
    CollectColors(m_root, colors, count);
    for (int32_t i = 0; i < count; i++)
        palette.SetEntry(i, colors[i].channel[2], colors[i].channel[1], colors[i].channel[0], colors[i].channel[3]);
}

uint8_t ColorOctree::IndexOf(const ColorQuad &color) const
{
    const ColorOctreeNode *node = m_root;
    while (!node->isLeaf && node->level != m_leafLevel)
        node = node->children[ChildIndex(*node, color)];
    return static_cast<uint8_t>(node->paletteIndex);
}

}
