/*
 * BBSupport.hpp - what of BB_Support.dll (Blue Byte's support library) has an effect on the game. Its trace file, its report
 * boxes, its crash handler and its stack dumps are not rebuilt: S4Rebuild.exe has its own log and crash logger.
 */
#ifndef S4R_ENGINE_BBSUPPORT_HPP
#define S4R_ENGINE_BBSUPPORT_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {

class BBSupport {
public:
    /* copies at most size - 1 characters and terminates; nothing when destination is NULL or size is 0 */
    static void CopyBoundedString(char *destination, const char *source, uint32_t size);
    /* the folder Log\ of the trace files, which other parts of the game write into as well */
    static void CreateLogDirectory();
    /* from the start of the game: when MSVCRT's operator new or malloc fails, a reserve is freed and CBBMemoryException is
       thrown */
    static void ActivateNewHandler();
    static const char *DllVersionString();
    /* the registry value HKLM\Software\BlueByte, "Developer", holds one of two codes */
    static bool IsDevelopmentMachine();
    /* the registry value "DeveloperId" of a development machine, else 0 */
    static uint32_t DevelopmentMachineId();
    /* the TimeDateStamp of a loaded module's header; 0 when it is none */
    static uint32_t GetModuleTimeDateStamp(const void *module);
};

} /* namespace engine */

#endif
