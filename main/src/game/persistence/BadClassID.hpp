/* game/persistence/BadClassID.hpp - CPersistence::BadClassID, the persistence bad-class-ID error (RTTI
 * .?AVBadClassID@CPersistence@@). The original nests it in CPersistence; it has its own header here, as the task asks for one
 * header per type. */
#ifndef S4R_GAME_PERSISTENCE_BADCLASSID_HPP
#define S4R_GAME_PERSISTENCE_BADCLASSID_HPP

#include "game/persistence/Error.hpp"

namespace game::persistence {

class BadClassID final : public Error {
public:
    /* 0x408980 (virtual slot 0; thiscall, no stack argument, ret; returns the message
     * 'persistence bad class ID' at 0x626858). The object is not read. */
    const char *What() override;

    /* throws a new object with the game's throw info 0x60C8E8 (on an unknown class id); does not return (not declared so: the callers
     * keep their ret) */
    static void Throw();
};

}

/* 0x408980 (the thunk of What for the hook; thiscall, no stack argument, ret) */
const char *CC_THISCALL S4R_BadClassID_What(game::persistence::BadClassID *self);

#endif
