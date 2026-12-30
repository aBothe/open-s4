/* crt/QuickSort.cpp - crt::QuickSort and crt::BinarySearch, written from the listing of msvcrt.dll (qsort: median of
 * three, the runs of 8 or fewer by selection of the largest, the larger partition on a stack). Which of two equal
 * elements comes first decides seeds and saves, so no other sort may take its place. */
#include "crt/Msvcrt.hpp"

#include <stdint.h>

namespace crt {
namespace {

constexpr size_t kShortRun = 8;
constexpr int    kStackDepth = 8 * sizeof(void *) - 2;

void Swap(char *a, char *b, size_t width)
{
    if (a == b)
        return;
    while (width--) {
        const char byte = *a;
        *a++ = *b;
        *b++ = byte;
    }
}

void ShortSort(char *low, char *high, size_t width, CompareFunction compare)
{
    while (high > low) {
        char *largest = low;
        for (char *p = low + width; p <= high; p += width)
            if (compare(p, largest) > 0)
                largest = p;
        Swap(largest, high, width);
        high -= width;
    }
}

} /* namespace */

void __cdecl QuickSort(void *base, size_t count, size_t width, CompareFunction compare)
{
    if (base == nullptr || compare == nullptr || width == 0 || count < 2)
        return;
    char *lowStack[kStackDepth];
    char *highStack[kStackDepth];
    int   depth = 0;
    char *low = static_cast<char *>(base);
    char *high = low + width * (count - 1);
    for (;;) {
        const size_t size = static_cast<size_t>(high - low) / width + 1;
        if (size <= kShortRun) {
            ShortSort(low, high, width, compare);
        } else {
            char *middle = low + (size / 2) * width;
            if (compare(low, middle) > 0)
                Swap(low, middle, width);
            if (compare(low, high) > 0)
                Swap(low, high, width);
            if (compare(middle, high) > 0)
                Swap(middle, high, width);
            char *up = low;
            char *down = high;
            for (;;) {
                if (middle > up) {
                    do
                        up += width;
                    while (up < middle && compare(up, middle) <= 0);
                }
                if (middle <= up) {
                    do
                        up += width;
                    while (up <= high && compare(up, middle) <= 0);
                }
                do
                    down -= width;
                while (down > middle && compare(down, middle) > 0);
                if (down < up)
                    break;
                Swap(up, down, width);
                if (middle == down)
                    middle = up;
            }
            down += width;
            if (middle < down) {
                do
                    down -= width;
                while (down > middle && compare(down, middle) == 0);
            }
            if (middle >= down) {
                do
                    down -= width;
                while (down > low && compare(down, middle) == 0);
            }
            if (static_cast<intptr_t>(down - low) >= static_cast<intptr_t>(high - up)) {
                if (low < down) {
                    lowStack[depth] = low;
                    highStack[depth] = down;
                    ++depth;
                }
                if (up < high) {
                    low = up;
                    continue;
                }
            } else {
                if (up < high) {
                    lowStack[depth] = up;
                    highStack[depth] = high;
                    ++depth;
                }
                if (low < down) {
                    high = down;
                    continue;
                }
            }
        }
        if (--depth < 0)
            return;
        low = lowStack[depth];
        high = highStack[depth];
    }
}

void *__cdecl BinarySearch(const void *key, const void *base, size_t count, size_t width, CompareFunction compare)
{
    if ((base == nullptr && count != 0) || width == 0 || compare == nullptr)
        return nullptr;
    const char *low = static_cast<const char *>(base);
    const char *high = low + (count - 1) * width;
    while (low <= high) {
        const size_t half = count / 2;
        if (half == 0) {
            if (count != 0 && compare(key, low) == 0)
                return const_cast<char *>(low);
            break;
        }
        const size_t below = (count & 1) != 0 ? half : half - 1; /* the elements before the middle one */
        const char  *middle = low + below * width;
        const int    order = compare(key, middle);
        if (order == 0)
            return const_cast<char *>(middle);
        if (order < 0) {
            high = middle - width;
            count = below;
        } else {
            low = middle + width;
            count = half;
        }
    }
    return nullptr;
}

} /* namespace crt */
