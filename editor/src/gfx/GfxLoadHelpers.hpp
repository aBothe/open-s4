/* GfxLoadHelpers.hpp - what GfxManager_Load.cpp and GfxManager_Files.cpp share: the std::string steps the listings
 * inline, the trace import of BB_Support.dll and the source path the original hands to BaseLib. No types. */
#ifndef S4E_GFX_GFXLOADHELPERS_HPP
#define S4E_GFX_GFXLOADHELPERS_HPP

#include <stdint.h>

#include "Original.hpp"
#include "msvc6.h"

namespace editor {

/* the string at 0x456C18 */
inline constexpr char kGfxManagerSourceFile[] = "D:\\_SourceSafe\\Settlers4Project\\mapeditor\\GfxManager.cpp";

/* BBSupportTracePrintF (BB_Support.dll, cdecl; level, format, arguments), through its IAT slot */
template <class... Arguments> inline void GfxTrace(const char *format, Arguments... arguments)
{
    using TracePrintF = void(CC_CDECL *)(unsigned level, const char *format, ...);
    reinterpret_cast<TracePrintF>(OriginalGlobal<uintptr_t>(0x445028))(2, format, arguments...);
}

/* std::string(text, 0, npos): the copy a function takes by value (0x401BC0); the callee releases it */
inline msvc6::MsvcString PassedCopy(const msvc6::MsvcString &text)
{
    msvc6::MsvcString copy;
    copy.InitSubstring(text, 0, msvc6::MsvcString::npos, 0);
    return copy;
}

/* text.erase(0, npos) and the destructor, the end of a string's life as the listings inline it */
inline void ReleaseString(msvc6::MsvcString &text)
{
    text.Erase(0, msvc6::MsvcString::npos);
    text.Free();
}

} // namespace editor

#endif
