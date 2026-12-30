/* game/persistence/CUnique.hpp - CUnique (RTTI), a persistent object with a unique id: the vptr and the id. The classes
 * derived from it are not rebuilt as such; here it is only what the constructor from a stream (0x40C4E0) builds. */
#ifndef S4R_CUNIQUE_HPP
#define S4R_CUNIQUE_HPP

#include "game/persistence/CPersistence.hpp"

namespace game::persistence {

class CUnique : public CPersistence {
public:
    explicit CUnique(uint32_t readId) : id(readId) {}

    /* slot 0 (0x40C510, the base's): the dword at 0x6829F0 */
    uint32_t StampValue() const override;
    /* slot 1 (pure in the original): ends the program as a pure call does */
    void Save(io::stream::TextWriter &stream) override;

    uint32_t id;
};

static_assert(sizeof(CUnique) == 8, "CUnique");
static_assert(offsetof(CUnique, id) == 4, "CUnique::id");

}

#endif
