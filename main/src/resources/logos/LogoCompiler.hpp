/* resources/logos/LogoCompiler.hpp - compiles the players' logos, HerFig_0.png ... in a working folder, into the graphics
 * files 1.gfx, 1.gil, 1.pi2, 1.pi4, 1.p24, 1.p25, 1.p26, 1.p44, 1.p45, 1.p46
 *
 * The object of RTComp.dll ("run time compiler"; GetLibInstance, 0x50 bytes, constructor 0x100026D0, vtable 0x100190AC),
 * rebuilt as a class of the program. The name is a guess after its job. The methods follow the five vtable slots. */
#ifndef S4R_LOGO_COMPILER_HPP
#define S4R_LOGO_COMPILER_HPP

#include "resources/logos/LogoError.hpp"

namespace resources::logos {

class LogoCompiler final {
public:
    static constexpr int32_t kPlayerCount = 8;
    static constexpr int32_t kMaximumLogoCount = 8;

    /* the one compiler of the program, in place of the DLL's */
    static LogoCompiler &Instance();

    /* slot 0, 0x10002720: the folder of Compile, absolute or relative to the current one; it must exist now */
    LogoError SetWorkingPath(const char *path);
    /* slot 1, 0x100027F0: the players' colours, red, green, blue. Stored and never used, as in the DLL. */
    void SetColours(const uint8_t (&colours)[kPlayerCount][3]);
    /* slot 2, 0x10002830: compiles HerFig_0.png to HerFig_<logoCount - 1>.png */
    LogoError Compile(int32_t logoCount);
    /* slot 3, 0x10003570: the file of the last failed Compile; null before the first failure. It is kept after a
       success, and arguments or paths that are refused do not set it. */
    const char *ErrorFile() const { return m_hasErrorFile ? m_errorFile : nullptr; }
    /* slot 4, 0x10003580: reads the header of a PNG file. depth is the bits a pixel. False leaves the outputs alone. */
    static bool ProbeImage(const char *fileName, int32_t &width, int32_t &height, int32_t &depth);

private:
    static constexpr uint32_t kPathCapacity = 0x400;
    static constexpr uint32_t kFileNameCapacity = 0x20;

    void SetErrorFile(const char *fileName); /* 0x100036A0 */
    LogoError CompileInWorkingPath(int32_t logoCount);

    char    m_workingPath[kPathCapacity] = {};
    char    m_errorFile[kFileNameCapacity] = {};
    uint8_t m_colours[kPlayerCount][3] = {};
    bool    m_hasWorkingPath = false;
    bool    m_hasErrorFile = false;
    bool    m_hasColours = false;
};

}

#endif
