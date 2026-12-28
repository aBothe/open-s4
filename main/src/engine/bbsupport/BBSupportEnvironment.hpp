/*
 * BBSupportEnvironment.hpp - engine::bbsupport::BBSupportEnvironment: the machine and registry settings BB_Support.dll reads
 * (image base 0x18000000). The class is a guess: the functions have no this and share no state except the two registry caches.
 * Globals: 0x18007290 the cache of DeveloperFlags, 0x18007294 the cache of SupportFlags (both start as 0x80000000 on each call).
 * Registry: HKEY_LOCAL_MACHINE\Software\BlueByte, values "SupportFlags" and "DeveloperFlags" (DWORD, the top bit is masked off).
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTENVIRONMENT_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTENVIRONMENT_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportEnvironment {
public:
    /* 0x18001EDF (cdecl, no arguments, plain ret, returns eax): the value "SupportFlags" of the registry key, the top bit cleared;
       the cache 0x18007294 is 0x80000000 when the key or the value is missing */
    static unsigned SupportFlags();
    /* 0x18001E04 (cdecl, no arguments, plain ret, returns eax): the value "DeveloperFlags" with the same rules, but only when
       RebuiltBBSupport::IsMemoryErrorModeSet() is true; the cache 0x18007290 */
    static unsigned DeveloperFlags();
    /* 0x18001DA2 (stdcall, one argument: the window; ret 4): true when the window's rectangle is the whole screen (0,0 to the
       screen metrics SM_CXSCREEN and SM_CYSCREEN, both above 0) */
    static bool WindowCoversScreen(void *window);
    /* 0x18001F5C (stdcall, one argument: the text; ret 4): copies a text of 1 to 0x1000 characters to the clipboard as CF_TEXT;
       the clipboard is only opened when the text is in that range */
    static void CopyTextToClipboard(const char *text);
};

/* the hook thunks: each keeps the calling convention and the ret N of its original entry */
unsigned CC_CDECL S4R_BBSupportEnvironment_SupportFlags();
unsigned CC_CDECL S4R_BBSupportEnvironment_DeveloperFlags();
bool CC_STDCALL S4R_BBSupportEnvironment_WindowCoversScreen(void *window);
void CC_STDCALL S4R_BBSupportEnvironment_CopyTextToClipboard(const char *text);

} /* namespace bbsupport */
} /* namespace engine */

#endif
