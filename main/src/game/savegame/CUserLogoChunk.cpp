/* game/savegame/CUserLogoChunk.cpp - see CUserLogoChunk.hpp. The original's EH frames only destroy the file object and
   are not reproduced. */
#include "CS4InvalidMapException.hpp"
#include "game/savegame/CUserLogoChunk.hpp"

#include "game/EntityConstants.hpp"
#include "io/CFileEx.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "msvc6_crt.h"
#include "util/BoundedText.hpp"

namespace game::savegame {
namespace {

constexpr uint32_t CHUNK_BEGIN = 0x2E642B9C;
constexpr uint32_t CHUNK_END = 0x2D642B9D;
constexpr int OPEN_READ = 6;
constexpr int OPEN_WRITE = 0xA;

/* the extensions of the logo files: entries of 5 bytes (".gfx", ".gil", ...), ended by an empty one */
const char kLogoExtensions[] = ".gfx\0.gil\0.p24\0.p25\0.p26\0.p44\0.p45\0.p46\0.pi2\0.pi4\0\0\0\0\0\0";
constexpr int EXTENSION_BYTES = 5;

template <size_t Size> void LogoPath(char (&path)[Size], const char *extension)
{
    util::FormatText(path, "Gfx\\%d%s", 1, extension);
}

} /* namespace */

void CC_STDCALL CUserLogoChunk::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(CHUNK_BEGIN);
    uint32_t version;
    stream.Read(&version, 4);
    if (version != 0)
        CS4InvalidMapException::Throw();
    for (const char *extension = kLogoExtensions; *extension != '\0'; extension += EXTENSION_BYTES) {
        char path[0x100];
        LogoPath(path, extension);
        io::CFileEx file;
        S4R_CFileEx_OpenC(FileEx_Base(&file), path, OPEN_WRITE, false, FILEEX_H, 0x5C);
        uint32_t size = stream.ReadDword();
        void *data = game_new(size);
        stream.Read(data, size);
        S4R_CFileEx_Write(FileEx_Base(&file), data, 1, size, FILEEX_H, 0x78);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
        game_delete(data);
    }
    stream.ReadDwordExpect(CHUNK_END);
}

void CC_STDCALL CUserLogoChunk::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(CHUNK_BEGIN);
    const uint32_t version = 0;
    stream.WriteBytes(&version, 4);
    for (const char *extension = kLogoExtensions; *extension != '\0'; extension += EXTENSION_BYTES) {
        char path[0x100];
        LogoPath(path, extension);
        io::CFileEx file;
        S4R_CFileEx_OpenC(FileEx_Base(&file), path, OPEN_READ, false, FILEEX_H, 0x5C);
        long size = S4R_CFileEx_GetSize(&file);
        void *data = game_new(size);
        S4R_CFileEx_Read(FileEx_Base(&file), data, 1, size, FILEEX_H, 0x6E);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
        stream.WriteDword(size);
        stream.WriteBytes(data, size);
        game_delete(data);
    }
    stream.WriteTag(CHUNK_END);
}

} /* namespace game::savegame */

void CC_STDCALL S4R_CUserLogoChunk_Load(void *self, io::stream::CMemStream *stream)
{
    static_cast<game::savegame::CUserLogoChunk *>(self)->game::savegame::CUserLogoChunk::Load(*stream);
}

void CC_STDCALL S4R_CUserLogoChunk_Save(void *self, io::stream::CMemStream *stream)
{
    static_cast<game::savegame::CUserLogoChunk *>(self)->game::savegame::CUserLogoChunk::Save(*stream);
}
