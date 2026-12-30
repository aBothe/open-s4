/* resources/logos/OutputFile.hpp - a file the logo compiler writes (the DLL uses fopen "wb" and fwrite) */
#ifndef S4R_OUTPUT_FILE_HPP
#define S4R_OUTPUT_FILE_HPP

#include "msvc6.h"

namespace resources::logos {

class OutputFile final {
public:
    OutputFile() = default;
    ~OutputFile() { Close(); }
    OutputFile(const OutputFile &) = delete;
    OutputFile &operator=(const OutputFile &) = delete;

    bool Create(const char *fileName);
    void Write(const void *bytes, uint32_t length);
    void Close();

private:
    HANDLE m_handle = INVALID_HANDLE_VALUE;
};

}

#endif
