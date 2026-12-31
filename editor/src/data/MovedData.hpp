/* MovedData.hpp - the variables of S4Editor.exe's .data without a starting value live in this DLL while the rebuilt code runs.
 * The range is from the last variables of the raw data (VA 0x463780, zero in the file: the text buffers below the
 * end of the raw data at 0x464000) to the end of the section (VA 0x4AA18C); pefile
 * gives .data raw 0x44F000 + 0x15000 and virtual 0x44F000 + 0x5B18C. The copy has the same offsets as the original, so
 * variables that overlap or lie next to each other keep their relation.
 *
 * Before Switch() an address is the exe's own. Switch() copies the range once, at the start of the hooked WinMain
 * (EditorWinMain); from then on Map() gives the copy. SwitchBack() copies the bytes back when the WinMain returns, so the
 * exe's atexit destructors and the C runtime's exit code (unhooked, with absolute addresses) see the final values.
 * S4REBUILD_EDITOR_DATA=0 keeps everything in the exe. The proof of the switch points is in MovedData.cpp. */
#pragma once

#include <stdint.h>

namespace editor::data {

class MovedData {
public:
    static constexpr uintptr_t kFirstAddress = 0x463780;
    static constexpr uintptr_t kEndAddress = 0x4AA18C;
    static constexpr uintptr_t kSize = kEndAddress - kFirstAddress;

    /* the address to use for an address of the exe: the copy inside the range while it is active, else the address */
    static uintptr_t Map(uintptr_t address)
    {
        if (s_active && address >= kFirstAddress && address < kEndAddress)
            return reinterpret_cast<uintptr_t>(s_bytes) + (address - kFirstAddress);
        return address;
    }

    /* copies the range of the exe into the copy and makes Map() use it; logs the moved globals */
    static void Switch();

    /* copies the copy back into the exe and makes Map() the identity again (before the exit of the process) */
    static void SwitchBack();

    /* the standalone exe (editor\standalone): the range is the copy from the start, zero as the exe's file has it (checked:
     * no byte of the raw data in the range is non-zero, and the rest of the section has no starting value). No exe memory
     * is read or written; Switch() and SwitchBack() do nothing. The initialisers then write their values into the copy. */
    static void ActivateOwnStorage();

private:
    static inline bool s_active = false;
    static inline bool s_ownStorage = false;
    alignas(16) static inline uint8_t s_bytes[kSize];
};

static_assert(MovedData::kSize == 0x46A0C, "the variables of S4Editor.exe without a starting value");

} // namespace editor::data
