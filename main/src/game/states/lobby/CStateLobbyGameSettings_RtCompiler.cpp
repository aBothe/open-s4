/* game/states/lobby/CStateLobbyGameSettings_RtCompiler.cpp - 0x4CF910: compiles the logo graphics with RTComp.dll.
 *
 * The working path of the compiler (the object at 0x7B93E8) is "Logo\Current"; it gets the colours of the eight players and
 * compiles GFX file 8. On success the files "1.<ext>" of Logo\Current are moved over "GFX\1.<ext>"; on an error they are
 * deleted. Not reproduced: the SEH frame (the strings are released by guards). */
#include <windows.h>
#include "s4.h"
#include "msvc6_string.h"
#include "msvc6_runtime.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "BBSupportImports.h"
#include "UnwindGuard.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CGameStateHandler.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"

namespace {
/* the methods of RTComp's object (stdcall with the object as the first argument; only these four are used) */
using RtSetWorkingPathFn = int (CC_STDCALL *)(void *, const char *);
using RtSetColoursFn = void (CC_STDCALL *)(void *, const uint8_t *);
using RtCompileFn = int (CC_STDCALL *)(void *, int);
using RtErrorFileFn = const char *(CC_STDCALL *)(void *);

constexpr int kExtensionCount = 11; /* the last one is the empty string that ends the loops */

void *Compiler() { return reinterpret_cast<void *>(::game::CGameStateHandler::StateModuleAux()); }

void Append(msvc6::MsvcString &s, const char *text) { msvcp_string_append(&s, text, static_cast<unsigned>(strlen(text))); }

void MakeWritable(const msvc6::MsvcString &file)
{
    if (!SetFileAttributesA(file.CStr(), FILE_ATTRIBUTE_NORMAL))
        S4R_Trace("::SetFileAttributes() at file %s failed!", file.CStr());
}

void Remove(const msvc6::MsvcString &file)
{
    if (!DeleteFileA(file.CStr()))
        S4R_Trace("::DeleteFile() at file %s failed!", file.CStr());
}
}

namespace game::states::lobby {

/* 0x4cf910 (cdecl, no arguments; ret 0): returns 0, -6 (the working path could not be set) or -7 (compile error) */
int32_t CStateLobbyGameSettings::CheckRtCompiler()
{
    static const char *const kExtensions[kExtensionCount] = {".gfx", ".gil", ".p24", ".p25", ".p26", ".p44",
                                                             ".p45", ".p46", ".pi2", ".pi4", ""};
    msvc6::MsvcString extensions[kExtensionCount];
    for (msvc6::MsvcString &extension : extensions)
        extension.InitEmpty();
    msvc6::UnwindGuard freeExtensions([&] {
        for (int i = kExtensionCount - 1; i >= 0; i--)
            extensions[i].Free();
    });
    for (int i = 0; i < kExtensionCount; i++)
        extensions[i].Assign(kExtensions[i]);

    if (reinterpret_cast<RtSetWorkingPathFn>(VFUNC(Compiler(), 0))(Compiler(), "Logo\\Current") != 0) {
        BBSupportTracePrintF(3, "RTComp: Could not set Working Path!");
        return -6;
    }

    char cwd[0x104];
    GetCurrentDirectoryA(sizeof(cwd), cwd);
    uint8_t  colours[8][3];
    uint32_t colour[3] = {0, 0, 0};
    for (int player = 0; player < 8; player++) {
        ::engine::IGfxEngine::Current()->GetPlayerColor(player, colour);
        for (int channel = 0; channel < 3; channel++)
            colours[player][channel] = static_cast<uint8_t>(colour[channel]);
    }
    reinterpret_cast<RtSetColoursFn>(VFUNC(Compiler(), 1))(Compiler(), &colours[0][0]);

    msvc6::MsvcString logoPath;
    logoPath.InitEmpty();
    msvc6::UnwindGuard freeLogoPath([&] { logoPath.Free(); });
    logoPath.Assign(cwd);
    Append(logoPath, "\\");
    Append(logoPath, "Logo\\Current");
    Append(logoPath, "\\1");

    msvc6::MsvcString gfxPath;
    gfxPath.InitEmpty();
    msvc6::UnwindGuard freeGfxPath([&] { gfxPath.Free(); });
    gfxPath.Assign(cwd);
    Append(gfxPath, "\\GFX\\1");

    const int error = reinterpret_cast<RtCompileFn>(VFUNC(Compiler(), 2))(Compiler(), 8);
    if (error != 0) {
        char message[0x104];
        crt_sprintf(message, "RTComp Reported Error %d!", error);
        BBSupportTracePrintF(3, message);
        crt_sprintf(message, "RTComp Error loading file %s!",
                    reinterpret_cast<RtErrorFileFn>(VFUNC(Compiler(), 3))(Compiler()));
        BBSupportTracePrintF(3, message);
        for (const msvc6::MsvcString *extension = extensions; extension->CStr()[0] != '\0'; extension++) {
            msvc6::MsvcString file;
            msvc6::OperatorPlusString(&file, &logoPath, extension);
            msvc6::UnwindGuard freeFile([&] { file.Free(); });
            MakeWritable(file);
            Remove(file);
        }
        return -7;
    }

    for (const msvc6::MsvcString *extension = extensions; extension->CStr()[0] != '\0'; extension++) {
        msvc6::MsvcString source;
        msvc6::OperatorPlusString(&source, &logoPath, extension);
        msvc6::UnwindGuard freeSource([&] { source.Free(); });
        msvc6::MsvcString target;
        msvc6::OperatorPlusString(&target, &gfxPath, extension);
        msvc6::UnwindGuard freeTarget([&] { target.Free(); });
        MakeWritable(target);
        if (!CopyFileA(source.CStr(), target.CStr(), FALSE))
            S4R_Trace("::CopyFile() %s -> %s failed!", source.CStr(), target.CStr());
        MakeWritable(source);
        Remove(source);
    }
    return 0;
}

} /* namespace game::states::lobby */

/* 0x4cf910 (hook entry) */
int32_t CC_CDECL S4R_CStateLobbyGameSettings_CheckRtCompiler()
{
    int32_t result = ::game::states::lobby::CStateLobbyGameSettings::CheckRtCompiler();
    S4R_NO_TAIL_JUMP();
    return result;
}
