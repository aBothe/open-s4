/* ToolEntryList6_Support.cpp - 0x413040: removes the entries that the map no longer allows. */
#include "tools/ToolEntryList6.hpp"

#include "mapsupport/RandomMapSetup.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* 0x4459B8: for each entry kind below 0x43, whether the player slot types 0 to 4 allow it */
constexpr uint8_t kKindAllowed[0x43 * 5] = {
    0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 0, 0, 0,
    0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0,
    0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1,
    1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 1, 0, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
};

} // namespace

int32_t ToolEntryList6::RemoveUnsupportedEntries() {
    int32_t index = 0;
    for (; index < count; ++index) {
        if (entries[index].kind < 0x43) {
            int32_t slot = static_cast<int32_t>(
                mapsupport::RandomMapSetup::Instance().SlotFirstValue(entries[index].value));
            if (slot < 5) {
                /* the index is not checked below 0, as in the original */
                if (kKindAllowed[5 * entries[index].kind + slot] == 0) {
                    RemoveEntry(entries[index].x, entries[index].y, 0);
                }
            }
        }
        /* read again: the removal may have moved another entry here */
        const ToolEntry6 &entry = entries[index];
        int32_t cell = entry.y * MapWidthGlobal() + entry.x;
        if (CellInfoGlobal()[cell * 4 + 2] != 0 && entry.kind != 0xC9 && entry.kind != 0xCA && entry.kind != 0xCB) {
            RemoveEntry(entry.x, entry.y, 0);
        }
    }
    return index;
}

int32_t CC_THISCALL S4R_ToolEntryList6_RemoveUnsupportedEntries(ToolEntryList6 *self) {
    return self->RemoveUnsupportedEntries();
}

} // namespace tools
} // namespace editor
