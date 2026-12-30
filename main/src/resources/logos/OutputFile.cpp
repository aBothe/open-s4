/* resources/logos/OutputFile.cpp - see OutputFile.hpp. */
#include "resources/logos/OutputFile.hpp"

namespace resources::logos {

bool OutputFile::Create(const char *fileName)
{
    m_handle = CreateFileA(fileName, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    return m_handle != INVALID_HANDLE_VALUE;
}

/* write errors are ignored, as the DLL ignores what fwrite returns */
void OutputFile::Write(const void *bytes, uint32_t length)
{
    DWORD written = 0;
    WriteFile(m_handle, bytes, length, &written, nullptr);
}

void OutputFile::Close()
{
    if (m_handle != INVALID_HANDLE_VALUE)
        CloseHandle(m_handle);
    m_handle = INVALID_HANDLE_VALUE;
}

}
