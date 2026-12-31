/* ObjectInfoEntry.hpp - what objectInfo.xml says about one object. */
#pragma once

#include <stdint.h>

namespace editor {
namespace xml {

struct ObjectInfoEntry {
    uint8_t blocking;
    uint8_t building;
    uint8_t repellent;
};

static_assert(sizeof(ObjectInfoEntry) == 3, "ObjectInfoEntry is 3 bytes");

} // namespace xml
} // namespace editor
