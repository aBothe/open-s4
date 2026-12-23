/* game/savegame/CUserLogoChunk.cpp - see CUserLogoChunk.hpp. The original's EH frames only destroy the file object and
   are not reproduced. */
#include "game/savegame/CUserLogoChunk.hpp"

#include "game/EntityConstants.hpp"
#include "io/CFileEx.hpp"
#include "s4.h"

namespace game::savegame {
namespace {

constexpr uint32_t CHUNK_BEGIN = 0x2E642B9C;
constexpr uint32_t CHUNK_END = 0x2D642B9D;
constexpr int OPEN_READ = 6;
constexpr int OPEN_WRITE = 0xA;

/* the extensions of the logo files: entries of 5 bytes (".gfx", ".gil", ...), ended by an empty one */
const char *LogoExtensions() { return reinterpret_cast<const char *>(0x006268AC); }
constexpr int EXTENSION_BYTES = 5;

void LogoPath(char *path, const char *extension)
{
    typedef int (CC_CDECL *Sprintf)(char *, const char *, ...);
    ((Sprintf)IAT_PTR(0x005C1780))(path, "Gfx\\%d%s", 1, extension);
}

/* the invalid-map exception: an object that is only its vtable, thrown with _CxxThrowException. Does not return. */
void ThrowInvalidMap()
{
    const void *exception = reinterpret_cast<const void *>(0x005C1B88);
    ((void (CC_STDCALL *)(const void *, const void *))0x005B0280)(&exception, INVALID_MAP_EXCEPTION_INFO);
}

} /* namespace */

void CUserLogoChunk::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(CHUNK_BEGIN);
    uint32_t version;
    stream.Read(&version, 4);
    if (version != 0)
        ThrowInvalidMap();
    for (const char *extension = LogoExtensions(); *extension != '\0'; extension += EXTENSION_BYTES) {
        char path[0x100];
        LogoPath(path, extension);
        io::CFileEx file;
        FileEx_Construct(&file);
        S4R_CFileEx_OpenC(FileEx_Base(&file), path, OPEN_WRITE, false, FILEEX_H, 0x5C);
        uint32_t size = stream.ReadDword();
        void *data = game_new(size);
        stream.Read(data, size);
        S4R_CFileEx_Write(FileEx_Base(&file), data, 1, size, FILEEX_H, 0x78);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
        game_delete(data);
        FileEx_Destruct(&file);
    }
    stream.ReadDwordExpect(CHUNK_END);
}

void CUserLogoChunk::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(CHUNK_BEGIN);
    const uint32_t version = 0;
    stream.WriteBytes(&version, 4);
    for (const char *extension = LogoExtensions(); *extension != '\0'; extension += EXTENSION_BYTES) {
        char path[0x100];
        LogoPath(path, extension);
        io::CFileEx file;
        FileEx_Construct(&file);
        S4R_CFileEx_OpenC(FileEx_Base(&file), path, OPEN_READ, false, FILEEX_H, 0x5C);
        long size = S4R_CFileEx_GetSize(&file);
        void *data = game_new(size);
        S4R_CFileEx_Read(FileEx_Base(&file), data, 1, size, FILEEX_H, 0x6E);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
        stream.WriteDword(size);
        stream.WriteBytes(data, size);
        game_delete(data);
        FileEx_Destruct(&file);
    }
    stream.WriteTag(CHUNK_END);
}

} /* namespace game::savegame */

void CC_STDCALL S4R_CUserLogoChunk_Load(void *, io::stream::CMemStream *stream)
{
    game::savegame::CUserLogoChunk::Load(*stream);
}

void CC_STDCALL S4R_CUserLogoChunk_Save(void *, io::stream::CMemStream *stream)
{
    game::savegame::CUserLogoChunk::Save(*stream);
}
