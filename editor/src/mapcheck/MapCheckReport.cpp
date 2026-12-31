/* MapCheckReport.cpp - see MapCheckReport.hpp. The appends are std::string::append(const char *) of MSVCP60 (0x4451BC). */
#include "mapcheck/MapCheckReport.hpp"

namespace editor {
namespace mapcheck {

MapCheckReport::MapCheckReport(msvc6::MsvcString *text, int32_t mode) : text(text), mode(mode) {}

void MapCheckReport::Append(const char *line) { text->Append(line); }

void MapCheckReport::AppendUnlessCountOnly(const char *line) {
    if (mode == 0)
        text->Append(line);
}

} // namespace mapcheck
} // namespace editor
