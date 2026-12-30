/* resources/logos/LogoCompiler.cpp - see LogoCompiler.hpp.
 *
 * Differences from the DLL, none in the files of a successful run:
 *   - after a failure it closes its own files; the DLL calls _fcloseall, which closes every stream of MSVCRT.dll;
 *   - the working path and the error file are arrays here, not copies on the DLL's heap. */
#include "resources/logos/LogoCompiler.hpp"
#include "resources/logos/ColorOctree.hpp"
#include "resources/logos/GfxFileHeader.hpp"
#include "resources/logos/GfxImageHeader.hpp"
#include "resources/logos/LogoImage.hpp"
#include "resources/logos/LogoPalette.hpp"
#include "resources/logos/OutputFile.hpp"
#include "resources/logos/PngReader.hpp"
#include "resources/logos/ShadeTable.hpp"

namespace resources::logos {

namespace {

constexpr uint16_t kImageNumberBase = 0x170C;

/* the output files, in the order the DLL creates them */
enum OutputIndex { kGfx, kGil, kPi2, kP25, kP26, kP24, kPi4, kP45, kP46, kP44, kOutputCount };

constexpr const char *kOutputNames[kOutputCount] = {"1.gfx", "1.gil", "1.pi2", "1.p25", "1.p26",
                                                    "1.p24", "1.pi4", "1.p45", "1.p46", "1.p44"};
constexpr uint16_t kOutputTypes[kOutputCount] = {
    GfxFileHeader::kImages,      GfxFileHeader::kIndex,       GfxFileHeader::kIndex,       GfxFileHeader::kPaletteData,
    GfxFileHeader::kPaletteData, GfxFileHeader::kPaletteData, GfxFileHeader::kIndex,       GfxFileHeader::kPaletteData,
    GfxFileHeader::kPaletteData, GfxFileHeader::kPaletteData};

/* where the next image and palettes go, counted from the start of their file */
struct WritePositions {
    uint32_t image = sizeof(GfxFileHeader);
    uint32_t gradedPalette = sizeof(GfxFileHeader); /* in 1.p45, listed in 1.pi4 */
    uint32_t halvedPalette = sizeof(GfxFileHeader); /* in 1.p25, listed in 1.pi2 */
    uint16_t imageNumber = kImageNumberBase;
};

struct OutputSet {
    OutputFile     files[kOutputCount];
    WritePositions positions;
};

void WriteImage(OutputSet &output, const LogoImage &image)
{
    output.files[kGil].Write(&output.positions.image, sizeof(output.positions.image));
    GfxImageHeader header = {};
    header.width = image.Width();
    header.height = image.Height();
    header.offsetX = static_cast<int16_t>(1 - image.Width() / 2);
    header.offsetY = static_cast<int16_t>(1 - image.Height() / 2);
    header.number = ++output.positions.imageNumber;
    output.files[kGfx].Write(&header, sizeof(header));

    uint8_t encoded[LogoImage::kEncodedCapacity];
    const uint32_t length = image.Encode(encoded);
    output.files[kGfx].Write(encoded, length);
    output.positions.image += sizeof(header) + length;
}

/* one palette in the three pixel formats; only the 555 file has an index */
void WriteShadeTables(const LogoPalette &palette, bool isHalved, OutputFile &file555, OutputFile &index, OutputFile &file565,
                      OutputFile &file4444, uint32_t &position)
{
    ShadeTable table555(ShadeFormat::Rgb555, isHalved);
    ShadeTable table565(ShadeFormat::Rgb565, isHalved);
    ShadeTable table4444(ShadeFormat::Argb4444, isHalved);
    table555.Build(palette);
    table565.Build(palette);
    table4444.Build(palette);
    table555.Write(file555, &index, position);
    table565.Write(file565, nullptr, position);
    table4444.Write(file4444, nullptr, position);
}

void WriteLogo(OutputSet &output, const LogoImage &image, const LogoPalette &palette)
{
    WriteImage(output, image);
    OutputFile *files = output.files;
    WriteShadeTables(palette, false, files[kP45], files[kPi4], files[kP46], files[kP44], output.positions.gradedPalette);
    WriteShadeTables(palette, true, files[kP25], files[kPi2], files[kP26], files[kP24], output.positions.halvedPalette);
}

/* gives the image its indices and the palette its colours */
void Quantize(LogoImage &image, LogoPalette &palette)
{
    image.ReduceColors();
    ColorOctree octree;
    for (int32_t i = 0; i < LogoImage::kPixelCount; i++)
        octree.Add(image.PixelColor(i));
    octree.Reduce();
    octree.FillPalette(palette);
    const uint8_t transparentEntry = palette.ReserveFirstEntries();
    for (int32_t i = 0; i < LogoImage::kPixelCount; i++)
        image.SetIndex(i, octree.IndexOf(image.PixelColor(i)));
    image.MoveTransparentIndex(transparentEntry);
}

/* "HerFig_%d.png" (0x10003650); the index is one digit */
void LogoFileName(char (&name)[16], int32_t index)
{
    __builtin_memcpy(name, "HerFig_0.png", sizeof("HerFig_0.png"));
    name[7] = static_cast<char>('0' + index);
}

[[clang::require_constant_initialization]] LogoCompiler s_instance;

}

LogoCompiler &LogoCompiler::Instance()
{
    return s_instance;
}

LogoError LogoCompiler::SetWorkingPath(const char *path)
{
    if (path == nullptr || path[0] == '\0')
        return LogoError::WorkingPathUnavailable;
    uint32_t length = 0;
    while (path[length] != '\0')
        length++;
    char previous[kPathCapacity];
    GetCurrentDirectoryA(sizeof(previous), previous);
    if (length >= kPathCapacity || !SetCurrentDirectoryA(path))
        return LogoError::WorkingPathUnavailable;
    SetCurrentDirectoryA(previous);
    __builtin_memcpy(m_workingPath, path, length + 1);
    m_hasWorkingPath = true;
    return LogoError::None;
}

void LogoCompiler::SetColours(const uint8_t (&colours)[kPlayerCount][3])
{
    __builtin_memcpy(m_colours, colours, sizeof(m_colours));
    m_hasColours = true;
}

void LogoCompiler::SetErrorFile(const char *fileName)
{
    uint32_t length = 0;
    while (fileName[length] != '\0' && length < kFileNameCapacity - 1) {
        m_errorFile[length] = fileName[length];
        length++;
    }
    m_errorFile[length] = '\0';
    m_hasErrorFile = true;
}

LogoError LogoCompiler::Compile(int32_t logoCount)
{
    if (logoCount < 1 || logoCount > kMaximumLogoCount)
        return LogoError::LogoCount;
    if (!m_hasWorkingPath)
        return LogoError::NoWorkingPath;
    char previous[kPathCapacity];
    GetCurrentDirectoryA(sizeof(previous), previous);
    if (!SetCurrentDirectoryA(m_workingPath))
        return LogoError::WorkingPathUnavailable;
    const LogoError error = CompileInWorkingPath(logoCount);
    SetCurrentDirectoryA(previous);
    return error;
}

/* the files stay as far as they were written when a logo fails */
LogoError LogoCompiler::CompileInWorkingPath(int32_t logoCount)
{
    OutputSet output;
    for (int i = 0; i < kOutputCount; i++) {
        if (!output.files[i].Create(kOutputNames[i])) {
            SetErrorFile(kOutputNames[i]);
            return LogoError::OutputFile;
        }
        GfxFileHeader header = {};
        header.type = kOutputTypes[i];
        header.version = 1;
        output.files[i].Write(&header, sizeof(header));
    }

    for (int32_t logo = 0; logo < logoCount; logo++) {
        char fileName[16];
        LogoFileName(fileName, logo);
        LogoImage image;
        const LogoError error = image.Load(fileName);
        if (error != LogoError::None) {
            SetErrorFile(fileName);
            return error;
        }
        LogoPalette palette;
        Quantize(image, palette);
        image.CenterShape();
        image.AddBorder();
        palette.MakeOpaque();
        /* the DLL writes every logo twice */
        WriteLogo(output, image, palette);
        WriteLogo(output, image, palette);
    }
    return LogoError::None;
}

bool LogoCompiler::ProbeImage(const char *fileName, int32_t &width, int32_t &height, int32_t &depth)
{
    PngReader reader;
    if (!reader.Open(fileName) || !reader.ReadHeader())
        return false;
    width = static_cast<int32_t>(reader.Header().width);
    height = static_cast<int32_t>(reader.Header().height);
    depth = reader.Header().pixelDepth;
    return true;
}

}
