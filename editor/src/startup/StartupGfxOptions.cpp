/* StartupGfxOptions.cpp - the start-up option step of the editor's GfxManager (S4Editor.exe), see StartupGfxOptions.hpp.
 * The object is the global pointer at 0x48DB10. The two debug breaks (when BBSupportDbgReport answers 1) are kept as
 * they are in the listing. */
#include "startup/StartupGfxOptions.hpp"

#include "Original.hpp"
#include "gfx/GfxManager.hpp"
#include "startup/StartupGfxFileTables.hpp"

namespace editor {
namespace startup {
namespace {

/* the global GfxManager pointer, the BB_Support debug report (stdcall; level, file, line, message) and its IAT slot */
constexpr uintptr_t kGfxManagerGlobal = 0x48DB10;
constexpr uintptr_t kDebugReportImport = 0x445030;
/* the file name of the GfxManager.cpp assertions and the message text (the exe's bytes at 0x456C18 and 0x456CFC) */
const char *const kGfxManagerFile = "D:\\_SourceSafe\\Settlers4Project\\mapeditor\\GfxManager.cpp";
const char *const kNotLoadedMessage = "Could not open all necessary files!\nEs konnten nicht alle notwendigen Dateien ge\xf6" "ffnet werden!";
using DebugReportFunction = int32_t(CC_STDCALL *)(int32_t level, const char *file, uint32_t line, const char *message);

/* the function at 0x404730 (thiscall, the object only; not ported, same instructions as S4_Main.exe 0x587400) and the one at
 * 0x405000 (thiscall, one argument: 2 here; not ported, guess from the call) */
using UnportedObjectFunction = uintptr_t(CC_THISCALL *)(void *self);
using UnportedFileFunction = void(CC_THISCALL *)(void *self, int32_t file);

} // namespace

/* 0x404F10 */
uintptr_t CC_STDCALL S4R_ApplyStartupGfxOptions(int32_t mode, uint32_t firstOption, uint32_t secondOption)
{
    uint8_t *object = reinterpret_cast<uint8_t *>(OriginalGlobal<uintptr_t>(kGfxManagerGlobal));
    if (object == nullptr)
        return 0;

    /* the two option bytes of the object: +0xBF4 is set when the second option is zero, +0xBF5 is the first option */
    *(object + 0xBF4) = static_cast<uint8_t>(static_cast<uint8_t>(secondOption) == 0 ? 1 : 0);
    *(object + 0xBF5) = static_cast<uint8_t>(firstOption);

    if (*reinterpret_cast<uintptr_t *>(object + 0x894) != 0)
        S4R_GfxManager_PutAccessoryIcons(object);
    if (*reinterpret_cast<uintptr_t *>(object + 0x874) != 0)
        Original<UnportedObjectFunction>(0x404730)(object);

    const DebugReportFunction debugReport = reinterpret_cast<DebugReportFunction>(OriginalGlobal<uintptr_t>(kDebugReportImport));
    uintptr_t entry = 0;
    if (mode == 1) {
        GfxManager *gfx = reinterpret_cast<GfxManager *>(object);
        if (!gfx->EnableGfxFile(2, 10, 1, -1)) {
            if (debugReport(1, kGfxManagerFile, 0x899, kNotLoadedMessage) == 1)
                __builtin_debugtrap();
        }

        /* the entry of file 2 in the table at +0x844 (plus its 0x14-byte header) */
        entry = *reinterpret_cast<uintptr_t *>(object + 0x844);
        if (entry == 0) {
            if (debugReport(1, kGfxManagerFile, 0x89C, kNotLoadedMessage) == 1)
                __builtin_debugtrap();
            return 0;
        }
        return entry + 0x14;
    }

    if (mode == 0)
        Original<UnportedFileFunction>(0x405000)(object, 2);
    return entry;
}

} // namespace startup
} // namespace editor
