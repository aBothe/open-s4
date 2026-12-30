/*
 * PeResourceFile.hpp - PeResourceFile: the resources of a PE file, read from the file's bytes. The file is not loaded as a
 * module; only its resource directory is parsed. No counterpart in the game.
 */
#ifndef S4R_ENGINE_GFXENGINE_PERESOURCEFILE_HPP
#define S4R_ENGINE_GFXENGINE_PERESOURCEFILE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class PeResourceFile {
public:
    /* reads the whole file and keeps it; false when it cannot be read or is no PE file with resources */
    bool Open(const char *path);

    /* the data of the resource (type and id are numbers), in its first language; NULL when the file has none. The data
     * stays valid for the life of the program. */
    const uint8_t *Find(uint16_t type, uint16_t id, uint32_t &size) const;

private:
    /* size bytes at the relative virtual address; NULL when no section holds them */
    const uint8_t *AtAddress(uint32_t address, uint32_t size) const;
    /* the entry with the number id in the directory at offset (from the resource root); the first entry without an id.
     * Returns the entry's offset word, or 0 when there is none */
    uint32_t Entry(uint32_t offset, const uint16_t *id) const;

    const uint8_t *bytes = nullptr;
    uint32_t length = 0;
    const uint8_t *resources = nullptr; /* the root of the resource directory */
    uint32_t resourcesSize = 0;
};

} // namespace engine::gfxengine

#endif
