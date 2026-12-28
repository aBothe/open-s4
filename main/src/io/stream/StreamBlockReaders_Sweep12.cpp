/* io/stream/StreamBlockReaders_Sweep12.cpp - 0x408480, 0x4084F0 and 0x408D40 (sweep 12). The CMemStream calls are the listing's:
 * InitDefault (0x408100), InitWrap (0x408140), InitEmpty (0x408170), InitOwned(false) (0x4081A0), Dtor (0x408130). The release
 * of the temporary string is the one the listing inlines (count byte at ptr - 1: 0 or 0xFF frees, else decrement). */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "io/stream/BasicIos.hpp"
#include "io/stream/CMemStream.hpp"
#include "io/stream/ReadQuotedString.hpp"
#include "io/stream/StreamBlockReaders_Sweep12.hpp"

namespace {

/* the throw of a failed read: the same object and info as CLoadedObjectMap::ReadId (0x5C1F8C, 0x60C8F8) */
void ThrowQuotedReadError()
{
    const void *exception = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F8C));
    msvc6::CxxThrowException(&exception, reinterpret_cast<const void *>(EXE_ADDRESS(0x0060C8F8)));
}

}

namespace io {
namespace stream {

void ReadThroughMemStream(void *reader, uint8_t *buffer, uint32_t bufferSize)
{
    CMemStream stream;
    stream.InitDefault();
    msvc6::UnwindGuard releaseStream([&stream] { stream.Dtor(); });
    stream.InitWrap(buffer, bufferSize);
    /* virtual slot 0 of the object, stdcall: (this, the stream); the callee pops both; ecx holds the stream at the call */
    ((void(CC_THISCALL *)(void *, void *, CMemStream *))VFUNC(reader, 0))(&stream, reader, &stream);
}

void ReadCountedBlock(void *reader, uint8_t **outData, uint32_t *outSize)
{
    CMemStream stream;
    stream.InitDefault();
    msvc6::UnwindGuard releaseStream([&stream] { stream.Dtor(); });
    /* first pass: no buffer, the slot counts the bytes through the stream's callbacks */
    stream.InitEmpty();
    ((void(CC_THISCALL *)(void *, void *, CMemStream *))VFUNC(reader, 1))(&stream, reader, &stream);
    /* the buffer of that size, owned (mode 3); second pass stores into it */
    stream.InitOwned(false);
    ((void(CC_THISCALL *)(void *, void *, CMemStream *))VFUNC(reader, 1))(&stream, reader, &stream);
    /* the listing writes the base first, then the size */
    *outData = stream.base;
    *outSize = stream.size;
}

msvc6::MsvcString *ReadQuotedStringValue(msvc6::MsvcString *result, msvc6::IStream *stream)
{
    /* the temporary's allocator byte is the low byte of the stream pointer (the listing stores that byte, not a value read) */
    msvc6::MsvcString token;
    token.allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(stream));
    token.ptr = nullptr;
    token.len = 0;
    token.res = 0;
    /* the unwind action of the listing's frame: the temporary is released on every exit, also when a throw passes */
    msvc6::UnwindGuard releaseToken([&token] { token.ReleaseShared(); });

    ReadQuotedString(*stream, token);
    if (BasicIos::Of(*stream).state & 6)
        ThrowQuotedReadError();

    /* the result: the allocator byte, an empty string, then the assign of the whole temporary (pos 0, count npos) */
    result->allocator = token.allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    MSVCP60_AssignStr(result, &token, 0u, MSVCP60_npos);
    return result;
}

}
}

/* hook thunks: the original's cdecl entries */
namespace io {
namespace stream {

void CC_CDECL S4R_ReadThroughMemStream(void *reader, uint8_t *buffer, uint32_t bufferSize)
{
    ReadThroughMemStream(reader, buffer, bufferSize);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_ReadCountedBlock(void *reader, uint8_t **outData, uint32_t *outSize)
{
    ReadCountedBlock(reader, outData, outSize);
    S4R_NO_TAIL_JUMP();
}

msvc6::MsvcString *CC_CDECL S4R_ReadQuotedStringValue(msvc6::MsvcString *result, msvc6::IStream *stream)
{
    msvc6::MsvcString *value = ReadQuotedStringValue(result, stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

}
}
