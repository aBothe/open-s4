/* game/savegame/ObjectText.hpp - the shared part of the object chunks that are written as text (animals, piles,
 * vehicles): see ObjectText.cpp. */
#ifndef S4R_OBJECTTEXT_HPP
#define S4R_OBJECTTEXT_HPP

#include "msvc6.h"
#include "io/CMapFile.hpp"

namespace game {
namespace savegame {

/* Writes the text chunk of the objects of the shared list whose flag (+0xA) matches: " 1 <count> " then each
 * matching object's Save into the stream, then a zero character; the text goes out as chunk `chunk`. When
 * restoreMask is set, the stream's exception mask is put back to its value before the writer changed it. */
void WriteObjectText(io::CMapFile *f, unsigned chunk, bool (*match)(uint8_t flag), bool restoreMask);

}
}

#endif
