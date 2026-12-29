/**
 * @file CFile.cpp
 * @brief io::CFile: BaseLib's file class
 * @details
 *   BaseLib's file classes (`File.h` / `FileEx.h` of the original). CFile, a `FILE*` from BaseLib's tracked fopen: open
 *   with mode bits, read, write, seek, tell, size, close, constructor and destructor (0x588EF0-0x5890E0, 0x407280,
 *   0x403B40). CFileEx (io/CFileEx.cpp) derives from it.
 *   Errors are thrown as `CBBFileException` through the game's `_CxxThrowException`.
 */

/*
 * CFile.cpp - io::CFile (..\BaseLib\Include\File.h)
 *
 * CFile (0x30 bytes) wraps a C stdio FILE*: open with a mode bit set, read, write, seek, tell, size and close
 * (0x588EF0-0x589130). The FILE* comes from BaseLib's tracked fopen (0x59ED00) and is removed from that list again on
 * close (io::FindOpenFile / io::RemoveOpenFile, io/OpenFileList.cpp; the tracked fopen itself is original).
 *
 * The vtable pointer is the compiler's: the constructors and the destructor do not store vptrs by hand. The two
 * constructors that the original builds with unwind frames (0x588C30, 0x588DF0) keep their states; a temporary CFile
 * they build is raw storage that the original fills field by field and never destroys with its destructor.
 */
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/OpenFileList.hpp"
#include "io/CFile.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

using io::CFile;
using io::MsvcFile;
using msvc6::MsvcString;

/* ------------------------------------------------------------------------ */
/* CFile                                                                     */
/* ------------------------------------------------------------------------ */

/* 0x588970: the fopen mode text of a set of mode bits; 't' / 'b' set the text flag (+0x14).
 * The original appends to a std::string; the text is only passed on to fopen. */
void ModeString(CFile *self, unsigned mode, char *out)
{
    out[0] = 0;
    if (mode & 0x20)
        strcat(out, "a");
    if (mode & 0x04)
        strcat(out, "r");
    if (mode & 0x08)
        strcat(out, "w");
    if (mode & 0x10)
        strcat(out, "+");
    if (mode & 0x01) {
        strcat(out, "t");
        self->isTextMode = 1;
    }
    if (mode & 0x02) {
        strcat(out, "b");
        self->isTextMode = 0;
    }
}

/* Appends a literal to a std::string the way the original's inlined basic_string::append does: the length is checked
 * against npos (_Xlen throws when the string cannot grow), the string grows (_Grow, keep = false), the characters are copied
 * and the string is terminated. */
static void AppendLiteral(MsvcString *text, const char *literal)
{
    unsigned literalLength = 0;
    while (literal[literalLength] != 0)
        ++literalLength;
    if (!(*msvcp_string_npos - text->len > literalLength))
        msvcp_xlen();
    if (literalLength == 0)
        return;
    if (!msvcp_string_grow(text, text->len + literalLength, false))
        return;
    __builtin_memcpy(text->ptr + text->len, literal, literalLength);
    text->len += literalLength;
    text->ptr[text->len] = 0;
}

/* 0x588970 (thiscall, two arguments: the mode bits (low byte), the std::string to append to; ret 8). Appends the letters
 * in the original's order: a, r, w, +, then t (which sets isTextMode to 1) and b (which sets it to 0). */
void io::CFile::AppendModeText(uint8_t mode, MsvcString *text)
{
    if ((mode & 0x20) != 0)
        AppendLiteral(text, "a");
    if ((mode & 0x04) != 0)
        AppendLiteral(text, "r");
    if ((mode & 0x08) != 0)
        AppendLiteral(text, "w");
    if ((mode & 0x10) != 0)
        AppendLiteral(text, "+");
    if ((mode & 0x01) != 0) {
        AppendLiteral(text, "t");
        isTextMode = 1;
    }
    if ((mode & 0x02) != 0) {
        AppendLiteral(text, "b");
        isTextMode = 0;
    }
}

void CC_THISCALL S4R_CFile_AppendModeText(io::CFile *self, uint8_t mode, MsvcString *text)
{
    self->AppendModeText(mode, text);
    S4R_NO_TAIL_JUMP();
}

/* 0x588F20: CFile::Open(const char *name, int mode, const char *file, int line) */
void CC_THISCALL S4R_CFile_OpenC(CFile *self, const char *name, int mode, const char *file, int line)
{
    char modeText[8];
    ModeString(self, (unsigned)mode, modeText);
    MsvcFile *fp       = TrackedFopen(name, modeText, file, line);
    FileFp(self)   = fp;
    if (!fp)
        ThrowFileException(io::FileExceptionCause::NotFound, name);
}

/* 0x588EF0: CFile::Open(const std::string &name, int mode, const char *file, int line) */
void CC_THISCALL S4R_CFile_Open(CFile *self, const MsvcString *name, int mode, const char *file, int line)
{
    S4R_CFile_OpenC(self, name->CStr(), mode, file, line);
}

/* 0x589000: fread(buf, size, count) */
size_t CC_THISCALL S4R_CFile_Read(CFile *self, void *buf, size_t size, size_t count, const char *file, int line)
{
    return crt_fread(buf, size, count, FileFp(self));
}

/* 0x589020: fwrite(buf, size, count) */
size_t CC_THISCALL S4R_CFile_Write(CFile *self, const void *buf, size_t size, size_t count, const char *file, int line)
{
    return crt_fwrite(buf, size, count, FileFp(self));
}

/* 0x589040: fseek; for SEEK_CUR also an ftell whose result is not used */
int CC_THISCALL S4R_CFile_Seek(CFile *self, long offset, int origin, const char *file, int line)
{
    int r = crt_fseek(FileFp(self), offset, origin);
    if (origin == SEEK_CUR)
        crt_ftell(FileFp(self));
    return r;
}

/* 0x589080: ftell */
long CC_THISCALL S4R_CFile_Tell(CFile *self, const char *file, int line)
{
    return crt_ftell(FileFp(self));
}

/* 0x589090 (virtual slot 4 of the CFile vtable): the file size, by seeking to the end and back */
long CFile::GetSize()
{
    long pos = crt_ftell(FileFp(this));
    crt_fseek(FileFp(this), 0, SEEK_END);
    long size = crt_ftell(FileFp(this));
    crt_fseek(FileFp(this), pos, SEEK_SET);
    return size;
}

long CC_THISCALL S4R_CFile_GetSize(CFile *self)
{
    /* qualified: CFileEx overrides GetSize, and this is the CFile body */
    const long result = self->CFile::GetSize();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5890D0: end of file (_IOEOF) */
int CC_THISCALL S4R_CFile_IsEof(CFile *self)
{
    return FileFp(self)->flag & 0x10;
}

/* 0x5890E0: close; removes the file from BaseLib's list of open files first */
int CC_THISCALL S4R_CFile_Close(CFile *self, const char *file, int line)
{
    MsvcFile *fp = FileFp(self);
    if (!fp)
        return 0;
    if (io::OpenFileEntry *entry = io::FindOpenFile(fp, "CFile::Close", file, line))
        io::RemoveOpenFile(entry);
    int r        = crt_fclose(FileFp(self));
    FileFp(self) = NULL;
    return r;
}

/* 0x407280 (thiscall, no arguments; ret 0; returns this): the name "test", the delimiters " /\n\r\t", isTextMode 1 and msvcFile 0.
 * field28 is not written, as in the original. */
CFile::CFile()
{
    name.InitEmpty();
    name.Assign("test");
    delimiters.InitEmpty();
    msvcFile = 0;
    isTextMode = 1;
    delimiters.Assign(" /\n\r\t");
}

io::CFile *CC_THISCALL S4R_CFile_ctor(CFile *self)
{
    return ::new (self) CFile();
}

/* 0x403B40: the destructor body: close the file, then release the delimiters and the name */
CFile::~CFile()
{
    S4R_CFile_Close(this, FILE_H, 0);
    delimiters.Free();
    name.Free();
}

void CC_THISCALL S4R_CFile_dtor(CFile *self)
{
    self->CFile::~CFile();
    S4R_NO_TAIL_JUMP();
}

/* 0x4039F0 (thiscall, no arguments; ret 0): the destructor body of the io::CFile at +4 of the owner (ecx). The owner's class is not
 * known. The steps are those of the destructor (0x403B40): Close (FILE_H, line 0), the two names released. The original runs them
 * under an SEH frame (handler 0x5B0A00, state 2 around the Close call); the unwind action of that frame is in the handler's scope
 * table, which the listing does not give, so the port has no unwind action. */
void CC_THISCALL S4R_CFile_DestroyMemberAt4(void *owner)
{
    CFile *file = reinterpret_cast<CFile *>(static_cast<uint8_t *>(owner) + 4);
    file->CFile::~CFile();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x403B20 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 6 of the vtable 0x5C1B68, the scalar deleting
 * destructor: the destructor body, then game_delete when bit 0 of the flags is set */
io::CFile *CC_THISCALL S4R_CFile_ScalarDeleting(CFile *self, uint8_t flags)
{
    self->CFile::~CFile();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

namespace io {
namespace {

/* what the original's IFSNode vtable holds: slots 3 to 5 are pure calls. IFSNode is abstract here, so the plain node that
 * 0x403AD0 builds is this class */
class PlainFileSystemNode final : public IFSNode {
public:
    msvc6::MsvcString *ReturnNameAddress() override
    {
        game_purecall();
        return nullptr;
    }
    long GetSize() override
    {
        game_purecall();
        return 0;
    }
    int32_t CallSlot2OfArgument(void *) override
    {
        game_purecall();
        return 0;
    }
};

} /* namespace */
} /* namespace io */

/* 0x403AD0 (thiscall, no arguments; ret 0): the base-part store of the IFSNode vptr, and nothing else. Nothing in the exe
 * calls it: the rebuilt code builds its objects with the compiler's vptr. */
void CC_THISCALL S4R_CFile_SetVtableOnly(CFile *self)
{
    ::new (static_cast<void *>(self)) io::PlainFileSystemNode;
    S4R_NO_TAIL_JUMP();
}

/* 0x403B00 (virtual slot 3): lea eax, [ecx+4]; ret: the address of the name member */
msvc6::MsvcString *io::CFile::ReturnNameAddress()
{
    return &name;
}

msvc6::MsvcString *CC_THISCALL S4R_CFile_ReturnNameAddress(CFile *self)
{
    msvc6::MsvcString *const result = self->CFile::ReturnNameAddress();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x403B10 (virtual slot 5; thiscall, one argument: obj; ret 4): calls the virtual slot 2 of obj with this as its one argument,
 * and returns what that call leaves in eax */
int32_t io::CFile::CallSlot2OfArgument(void *obj)
{
    return ((int32_t (CC_THISCALL *)(void *, void *))VFUNC(obj, 2))(obj, this);
}

int32_t CC_THISCALL S4R_CFile_Slot5(CFile *self, void *obj)
{
    const int32_t result = self->CFile::CallSlot2OfArgument(obj);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* The unwind actions of the two constructors (their SEH frames). The state is the number of live objects in the original's
 * terms: a state is written before the destruction of the object it names, so the action of a state releases the object
 * that was alive in that state. States 0 to 2: this (name, delimiters); 3 to 8: the temporary (the vptr stores of the
 * original are the compiler's). */
void io::CFile::UnwindConstruction(CFile &temporary, int32_t unwindState)
{
    while (unwindState != -1) {
        switch (unwindState) {
        case 0:
            unwindState = -1;
            break;
        case 1:
            name.Free();
            unwindState = 0;
            break;
        case 2:
            delimiters.Free();
            unwindState = 1;
            break;
        case 3:
            unwindState = 2;
            break;
        case 4:
            temporary.name.Free();
            unwindState = 3;
            break;
        case 5:
            temporary.delimiters.Free();
            unwindState = 4;
            break;
        case 6:
            unwindState = 2;
            break;
        case 7:
            temporary.name.Free();
            unwindState = 6;
            break;
        case 8:
            temporary.delimiters.Free();
            unwindState = 7;
            break;
        default:
            return;
        }
    }
}

/* 0x588C30 (thiscall, two arguments: the name (const char *), the mode (int); ret 8; returns this). The listing's state writes
 * are kept (see UnwindConstruction). Bug of the original kept: mode 0 closes this->msvcFile, which is never initialised here. */
io::CFile::CFile(const char *fileName, int32_t mode)
{
    /* the temporary of mode 0: raw storage that the original fills field by field and never destroys */
    alignas(8) uint8_t temporaryStorage[sizeof(CFile)];
    CFile &temporary = *reinterpret_cast<CFile *>(temporaryStorage);
    int32_t unwindState = 0;
    msvc6::UnwindGuard unwindOnThrow([&] { UnwindConstruction(temporary, unwindState); });

    name.allocator = static_cast<uint8_t>(mode); /* the listing stores the low byte of mode (no value) */
    name.ptr       = nullptr;
    name.len       = 0;
    name.res       = 0;
    delimiters.allocator = static_cast<uint8_t>(mode);
    delimiters.ptr       = nullptr;
    delimiters.len       = 0;
    delimiters.res       = 0;
    unwindState          = 2;

    if (mode == 0) {
        /* temporary: name "test", delimiters " /\n\r\t", isTextMode 1, msvcFile 0 (the same as the default constructor) */
        unwindState = 3;
        temporary.name.InitEmpty();
        temporary.name.Assign("test");
        unwindState = 4;
        temporary.delimiters.InitEmpty();
        unwindState         = 5;
        temporary.msvcFile  = 0;
        temporary.isTextMode = 1;
        temporary.delimiters.Assign(" /\n\r\t");

        crt_fclose(FileFp(this));                     /* bug of the original kept: this->msvcFile was never initialised */
        msvcFile = temporary.msvcFile;

        unwindState = 8;
        S4R_CFile_Close(&temporary, FILE_H, 0);
        unwindState = 7;
        temporary.delimiters.Free();
        unwindState = 6;
        temporary.name.Free();
    } else {
        /* _Grow(5, keep) then copy the delimiters, as the listing does */
        const unsigned delimiterLength = msvc6::StringOps<char>::Length(" /\n\r\t");
        if (msvcp_string_grow(&delimiters, delimiterLength, true)) {
            __builtin_memcpy(delimiters.ptr, " /\n\r\t", delimiterLength);
            delimiters.len = delimiterLength;
            delimiters.ptr[delimiterLength] = 0;
        }
        S4R_CFile_OpenC(this, fileName, mode, FILE_H, 0);
    }
    unwindOnThrow.Dismiss();
}

io::CFile *CC_THISCALL S4R_CFile_ConstructNamedMode(CFile *self, const char *name, int32_t mode)
{
    ::new (self) CFile(name, mode);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x588DF0 (thiscall, two arguments: the name (const msvc6::MsvcString *), the mode (int); ret 8; returns this). The temporary's
 * buffers are released with the inline release of the listing (ReleaseShared), not with _Tidy. */
io::CFile::CFile(DiscardingTemporary, const MsvcString *name, int32_t mode)
{
    /* the temporary: raw storage, built by the mode constructor and never destroyed by its destructor (the original's bug) */
    alignas(8) uint8_t temporaryStorage[sizeof(CFile)];
    CFile &temporary = *reinterpret_cast<CFile *>(temporaryStorage);
    int32_t unwindState = 0;
    msvc6::UnwindGuard unwindOnThrow([&] { UnwindConstruction(temporary, unwindState); });

    const uint8_t nameByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(name));
    this->name.allocator       = nameByte;
    this->name.ptr             = nullptr;
    this->name.len             = 0;
    this->name.res             = 0;
    delimiters.allocator       = nameByte;
    delimiters.ptr             = nullptr;
    delimiters.len             = 0;
    delimiters.res             = 0;
    unwindState                = 2;

    ::new (&temporary) CFile(name->CStr(), mode);
    unwindState    = 5;
    S4R_CFile_Close(&temporary, FILE_H, 0);
    temporary.delimiters.ReleaseShared();
    temporary.name.ReleaseShared();

    unwindOnThrow.Dismiss();
}

io::CFile *CC_THISCALL S4R_CFile_ConstructDiscardingTemporary(CFile *self, const MsvcString *name, int32_t mode)
{
    ::new (self) CFile(CFile::DiscardingTemporary{}, name, mode);
    S4R_NO_TAIL_JUMP();
    return self;
}
