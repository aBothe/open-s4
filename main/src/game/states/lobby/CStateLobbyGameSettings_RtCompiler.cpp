/* game/states/lobby/CStateLobbyGameSettings_RtCompiler.cpp - 0x4CF910: compiles the players' logo graphics
 * (resources::logos::LogoCompiler, which stands in for RTComp.dll).
 *
 * The working path of the compiler (the object at 0x7B93E8) is "Logo\Current"; it gets the colours of the eight players and
 * compiles GFX file 8. On success the files "1.<ext>" of Logo\Current are moved over "GFX\1.<ext>"; on an error they are
 * deleted. Not reproduced: the SEH frame (the strings are released by guards). */
#include <windows.h>
#include "msvc6.h"
#include "util/Traces.hpp"
#include "msvc6_string.h"
#include "msvc6_runtime.hpp"
#include "msvc6_crt.h"
#include "BBSupportImports.h"
#include "UnwindGuard.hpp"
#include "engine/IGfxEngine.hpp"
#include "resources/logos/LogoCompiler.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "util/BoundedText.hpp"

namespace {
constexpr int kExtensionCount = 11; /* the last one is the empty string that ends the loops */

void Append(msvc6::MsvcString &s, const char *text) { s.Append(text, static_cast<unsigned>(strlen(text))); }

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

    resources::logos::LogoCompiler &compiler = resources::logos::LogoCompiler::Instance();
    if (compiler.SetWorkingPath("Logo\\Current") != resources::logos::LogoError::None) {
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
    compiler.SetColours(colours);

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

    const int error = static_cast<int>(compiler.Compile(resources::logos::LogoCompiler::kMaximumLogoCount));
    if (error != 0) {
        char message[0x104];
        util::FormatText(message, "RTComp Reported Error %d!", error);
        BBSupportTracePrintF(3, message);
        util::FormatText(message, "RTComp Error loading file %s!", compiler.ErrorFile());
        BBSupportTracePrintF(3, message);
        for (const msvc6::MsvcString *extension = extensions; extension->CStr()[0] != '\0'; extension++) {
            msvc6::MsvcString file;
            msvc6::MsvcString::Concatenate(&file, &logoPath, extension);
            msvc6::UnwindGuard freeFile([&] { file.Free(); });
            MakeWritable(file);
            Remove(file);
        }
        return -7;
    }

    for (const msvc6::MsvcString *extension = extensions; extension->CStr()[0] != '\0'; extension++) {
        msvc6::MsvcString source;
        msvc6::MsvcString::Concatenate(&source, &logoPath, extension);
        msvc6::UnwindGuard freeSource([&] { source.Free(); });
        msvc6::MsvcString target;
        msvc6::MsvcString::Concatenate(&target, &gfxPath, extension);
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
