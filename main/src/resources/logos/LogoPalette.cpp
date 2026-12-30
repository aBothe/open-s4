/* resources/logos/LogoPalette.cpp - see LogoPalette.hpp. */
#include "resources/logos/LogoPalette.hpp"

namespace resources::logos {

void LogoPalette::SetEntry(int32_t entry, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    m_planes[0][entry] = red;
    m_planes[1][entry] = green;
    m_planes[2][entry] = blue;
    m_planes[3][entry] = alpha;
}

void LogoPalette::MakeOpaque()
{
    for (uint8_t &alpha : m_planes[3])
        alpha = 0xFF;
}

/* magenta after the cut to five bits */
bool LogoPalette::IsTransparent(int32_t entry) const
{
    return Red(entry) == 0xF8 && Green(entry) == 0 && Blue(entry) == 0xF8;
}

void LogoPalette::MoveUp(int32_t first)
{
    for (int32_t entry = kColorCount - 2; entry >= first; entry--)
        SetEntry(entry + 1, Red(entry), Green(entry), Blue(entry), Alpha(entry));
}

uint8_t LogoPalette::ReserveFirstEntries()
{
    /* 0x10003DF0 (thiscall, one argument: the palette; ret 4; returns eax) */
    int32_t swappedFrom = 0;
    for (int32_t entry = 0; entry < kColorCount; entry++) {
        if (!IsTransparent(entry) || IsTransparent(0))
            continue;
        SetEntry(entry, Red(0), Green(0), Blue(0), Alpha(0));
        SetEntry(0, 0xF8, 0, 0xF8, 0);
        swappedFrom = entry;
    }
    if (swappedFrom == 0)
        MoveUp(0);
    MoveUp(1); /* 0x10003EA0 */
    Clear(1);
    MoveUp(2); /* 0x10003F30 */
    Clear(2);
    return static_cast<uint8_t>(swappedFrom);
}

}
