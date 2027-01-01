/* util/MessageBox.cpp - see MessageBox.hpp */
#include "msvc6.h"
#include "util/MessageBox.hpp"
#include "util/Log.hpp"

namespace util {
int ShowMessage(HWND owner, const char *text, const char *caption, UINT flags)
{
    S4R_Log("message: [%s] %s", caption, text);
    char quiet[4];
    if (GetEnvironmentVariableA("S4REBUILD_QUIET", quiet, sizeof quiet) > 0)
        return (flags & MB_TYPEMASK) == MB_YESNO ? IDYES : IDOK;
    return MessageBoxA(owner, text, caption, flags);
}
}
