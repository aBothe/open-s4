/* MovedData.cpp - the switch of the zero-initialised data of S4Editor.exe into this DLL (see MovedData.hpp).
 *
 * Why the switch point is the hooked WinMain (EditorWinMain, 0x405900): the exe's CRT starts, runs the init table (0x44F000,
 * 41 entries) and then calls WinMain. Every initialiser runs before the switch, so it writes the exe's memory, and the
 * switch copies those values. The initialisers that are hooked are ported C++ and run before the switch as well:
 * ToolPalette::Construct, RandomMapSetup::Reset, ScaledValue stores, StartTickMeasurement, HexOffsetTable::Fill, the archive
 * and the standard streams. Their objects hold values only; none keeps a pointer into the range (checked by reading them),
 * so the copy holds everything they wrote. The unhooked initialisers (0x411190 CRC table, 0x411530 ground flags, 0x4050C0,
 * 0x4054A0) write values too, and the switch copies them. Nothing in the exe's .data or .rdata initialised part holds a
 * pointer into the range (scanned: the dwords there that fall in it are text and small tables).
 *
 * After the switch, the code that runs is: the ported code (OriginalGlobal / OriginalPointer, which map), the external DLLs
 * with the pointers that the ported code gives them after the switch (the GfxEngine's tick counter, the map generator's
 * host object), and the original code that is still called. The last one is checked: the rebuild names no unhooked
 * original function in its sources, the host object's vtable 0x445C0C is the one vtable that the ported code hands to
 * external code, and its slots 0x411380 and 0x411390 read the range, so they are hooked (S4R_HostGroundGridPointer and
 * S4R_HostCellInfoGridPointer). The exit path after WinMain returns runs the exe's atexit destructors and the CRT's exit
 * list (unhooked, with absolute addresses inside the range: the list at 0x4AA184 and 0x4AA188, the destructors of
 * 0x4054F0 ... 0x4340B0); SwitchBack gives them the bytes they expect. */
#include "data/MovedData.hpp"

#include <stdio.h>
#include <windows.h>

#include "data/MovedGlobalsLog.hpp"

/* the logger of EditorDllMain.cpp (writes to S4EditorRebuild.log next to the DLL) */
void S4R_Log(const char *format, ...);

namespace editor::data {

void MovedData::ActivateOwnStorage()
{
    s_ownStorage = true;
    s_active = true;
    LogMovedGlobals();                    /* the addresses that test scripts read and write */
}

void MovedData::Switch()
{
    if (s_ownStorage)
        return;
    char off[4] = "";
    if (GetEnvironmentVariableA("S4REBUILD_EDITOR_DATA", off, sizeof off) == 1 && off[0] == '0') {
        S4R_Log("program data stays in S4Editor.exe (S4REBUILD_EDITOR_DATA=0)");
        LogMovedGlobals();
        return;
    }
    if (s_active)
        return;
    __builtin_memcpy(s_bytes, reinterpret_cast<const void *>(kFirstAddress), kSize);
    s_active = true;
    S4R_Log("program data moved: 0x%x..0x%x to 0x%x", static_cast<unsigned>(kFirstAddress), static_cast<unsigned>(kEndAddress),
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(s_bytes)));
    LogMovedGlobals();
}

void MovedData::SwitchBack()
{
    if (!s_active || s_ownStorage)
        return;
    __builtin_memcpy(reinterpret_cast<void *>(kFirstAddress), s_bytes, kSize);
    s_active = false;
    S4R_Log("program data copied back to S4Editor.exe at the end of WinMain");
}

} // namespace editor::data
