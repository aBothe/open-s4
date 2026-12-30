/* crt/Open.cpp - fopen with MSVCRT.DLL's reading of the mode text (0x08671A of its SysWOW64 build). After the first
 * letter, 'a', 'w' and blanks are ignored, a flag given twice ('+', 't' or 'b', 'c' or 'n', 'S' or 'R', 'T', 'D') ends
 * the reading, and any other unknown letter, 'r' among them, fails the open. The UCRT refuses more of these texts. */
#include "crt/Msvcrt.hpp"

#include <errno.h>
#include <string.h>

namespace crt {

FILE *__cdecl OpenFile(const char *name, const char *mode)
{
    char     taken[32];
    unsigned length = 0;
    while (*mode == ' ')
        ++mode;
    if (*mode != '\0')
        taken[length++] = *mode++;
    bool plus = false, translation = false, commit = false, access = false, temporary = false, deletion = false;
    for (; *mode != '\0' && length < sizeof taken - 1; ++mode) {
        const char letter = *mode;
        bool       *seen = nullptr;
        if (letter == 'a' || letter == 'w' || letter == ' ')
            continue;
        if (letter == '+')
            seen = &plus;
        else if (letter == 't' || letter == 'b')
            seen = &translation;
        else if (letter == 'c' || letter == 'n')
            seen = &commit;
        else if (letter == 'S' || letter == 'R')
            seen = &access;
        else if (letter == 'T')
            seen = &temporary;
        else if (letter == 'D')
            seen = &deletion;
        else if (letter != 'N') {
            errno = EINVAL;
            return nullptr;
        }
        if (seen != nullptr) {
            if (*seen)
                break;
            *seen = true;
        }
        taken[length++] = letter;
    }
    taken[length] = '\0';
    return fopen(name, taken);
}

} /* namespace crt */
