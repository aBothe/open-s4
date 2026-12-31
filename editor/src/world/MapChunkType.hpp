/* MapChunkType.hpp - the types of the chunks of a map file, as 0x41BC20 reads and 0x41C6B0 writes them. The names are
 * guesses from the data each chunk holds. */
#ifndef S4E_WORLD_MAPCHUNKTYPE_HPP
#define S4E_WORLD_MAPCHUNKTYPE_HPP

#include <stdint.h>

namespace editor {
namespace world {

enum MapChunkType : uint32_t {
    kMapChunkEnd = 0,
    kMapChunkGeneralInformation = 1,
    kMapChunkPlayers = 2,
    kMapChunkTeams = 3,
    kMapChunkPreview = 4,
    kMapChunkCellInformation = 6,
    kMapChunkSettlers = 7,  /* the list of 0x48DAF8 */
    kMapChunkBuildings = 8, /* the list of 0x48DB00 */
    kMapChunkStacks = 9,    /* the list of 0x48DAFC */
    kMapChunkVictoryConditions = 0xA,
    kMapChunkText0B = 0xB, /* the text at 0x4879E8 */
    kMapChunkText0C = 0xC, /* the text at 0x4899F4 */
    kMapChunkGround = 0xD,
    kMapChunkText0E = 0xE, /* the text at 0x4859E4 */
    kMapChunkText0F = 0xF, /* the text at 0x48B9F4 */
    kMapChunkText10 = 0x10, /* the text at 0x47512C */
    kMapChunkEditorMarker = 0x40, /* the editor loads only maps that have it */
    kMapChunkSecondMarker = 0x41,
    kMapChunkVersion = 0x42
};

} // namespace world
} // namespace editor

#endif
