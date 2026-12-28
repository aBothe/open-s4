#include <windows.h>

#include "engine/ExeWipe.hpp"

namespace {
#include "engine/versions/Starts1516.inc"
}

unsigned engine::ExeWipe::WipeBody(uintptr_t hook)
{
    size_t low = 0, high = sizeof kFunctionStarts / sizeof kFunctionStarts[0];
    while (low < high) {
        const size_t middle = (low + high) / 2;
        if (kFunctionStarts[middle] <= hook)
            low = middle + 1;
        else
            high = middle;
    }
    const uintptr_t end = low < sizeof kFunctionStarts / sizeof kFunctionStarts[0] ? kFunctionStarts[low] : kTextEnd;
    const uintptr_t from = hook + 5;
    DWORD           protection;
    if (end <= from || !VirtualProtect(reinterpret_cast<void *>(from), end - from, PAGE_EXECUTE_READWRITE, &protection))
        return 0;
    for (uintptr_t at = from; at < end; ++at)
        *reinterpret_cast<uint8_t *>(at) = 0xCC;
    VirtualProtect(reinterpret_cast<void *>(from), end - from, protection, &protection);
    return static_cast<unsigned>(end - from);
}
