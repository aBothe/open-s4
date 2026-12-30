/* engine/NoExeMode.hpp - the test switch S4REBUILD_NOEXE=1: S4_Main.exe is only data. The one thing written into its image is
 * the jump at its entry point; our entry then closes its code and data sections, so any use of them left faults and is logged.
 * Temporary: S4Rebuild.exe will host the game itself and the injector with this switch goes away. */
#ifndef S4R_ENGINE_NOEXEMODE_HPP
#define S4R_ENGINE_NOEXEMODE_HPP

#include <windows.h>

#include <stdint.h>

namespace engine {

class NoExeMode {
public:
    /* reads the environment; first thing in DllMain, before anything writes into the exe. Off with S4REBUILD=0. */
    static void Read();
    static bool Active() { return s_active; }

    /* .text, .rdata (with the import table) and .data of the exe become PAGE_NOACCESS; the headers and .rsrc stay */
    static void ProtectExeImage();

    /* whether the address lies in the exe's image, and where that image starts */
    static bool Holds(uintptr_t address);
    static uintptr_t ImageBase();

    /* for the crash logger: names a fault that is a use of the exe's image, as exe+offset and module+offset */
    static void LogImageUse(const EXCEPTION_RECORD &record);

private:
    static bool s_active;
};

} // namespace engine

#endif
