#include "thrown/CBBFileException.hpp"
#include "util/CopyBoundedString.hpp"
#include <windows.h>
#include "util/BoundedText.hpp"

/* 0x180016CF (BB_Support.dll) */
CBBFileException::CBBFileException(io::FileExceptionCause cause_value, const char *name) : cause(cause_value)
{
    util::CopyBoundedString(fileName, name, sizeof fileName);
}

/* 0x1800171D (BB_Support.dll); the formats are the DLL's strings 0x1800720C, 0x18007224 and 0x18007240 */
bool CBBFileException::GetErrorMessage(char *buffer, uint32_t size)
{
    char message[0x408];
    __builtin_memset(message, 0, sizeof message);
    const char *format = "An file error occurred (\"%s\")!";
    if (cause == io::FileExceptionCause::NotFound)
        format = "File \"%s\" not found!";
    else if (cause == io::FileExceptionCause::ReadError)
        format = "Error reading file \"%s\"!";
    util::FormatText(message, format, fileName);
    util::CopyBoundedString(buffer, message, size);
    return true;
}
