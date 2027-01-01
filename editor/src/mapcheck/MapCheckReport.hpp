/* MapCheckReport.hpp - the text that the map check (0x420480) appends to. The caller's string already holds the name of
 * the current map; the check only appends. The mode (the second argument of 0x420480) makes the six section headers
 * depend on it: with mode 0 they are listed, otherwise the report only counts the problems. */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "msvc6_string.h"
#include "util/BoundedText.hpp"

namespace editor {
namespace mapcheck {

class MapCheckReport {
public:
    MapCheckReport(msvc6::MsvcString *text, int32_t mode);

    /* the line is appended in both modes (the original's unconditional appends) */
    void Append(const char *line);

    /* the line is appended only when mode is 0 (the six headers of 0x420480 test the mode argument at the call sites) */
    void AppendUnlessCountOnly(const char *line);

    /* sprintf into the 1024 byte line buffer of the original, then Append. The format and the arguments are the original's. */
    template <typename... Arguments> void AppendFormatted(const char *format, Arguments... arguments) {
        char line[kLineBytes];
        util::FormatText(line, format, arguments...);
        Append(line);
    }

    /* the same as AppendFormatted, but the line is appended only when mode is 0 */
    template <typename... Arguments> void AppendFormattedUnlessCountOnly(const char *format, Arguments... arguments) {
        if (mode != 0)
            return;
        AppendFormatted(format, arguments...);
    }

    /* the size of the original's line buffer (local_ccc, 1024 bytes) */
    static constexpr size_t kLineBytes = 1024;

private:
    msvc6::MsvcString *text;
    int32_t mode;
};

} // namespace mapcheck
} // namespace editor
