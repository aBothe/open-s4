/* game/objects/AnimalKind.hpp - AnimalKind: ObjectBase::type of an animal. Numbers and names of the script engine {id, name} table. */
#ifndef S4R_GAME_OBJECTS_ANIMALKIND_HPP
#define S4R_GAME_OBJECTS_ANIMALKIND_HPP

#include <stdint.h>

namespace game::simulation {

enum class AnimalKind : uint16_t {
    No_animal = 0x00,   /* ANIMAL_NO_ANIMAL */
    Boar = 0x01,   /* ANIMAL_BOAR */
    Darkbug = 0x02,   /* ANIMAL_DARKBUG */
    Darkbugbig = 0x03,   /* ANIMAL_DARKBUGBIG */
    Deerfe = 0x04,   /* ANIMAL_DEERFE */
    Deerma = 0x05,   /* ANIMAL_DEERMA */
    Fox = 0x06,   /* ANIMAL_FOX */
    Chicken = 0x07,   /* ANIMAL_CHICKEN */
    Jaguar = 0x08,   /* ANIMAL_JAGUAR */
    Rabbit = 0x09,   /* ANIMAL_RABBIT */
    Dolphin = 0x0A,   /* ANIMAL_DOLPHIN */
    Nessy = 0x0B,   /* ANIMAL_NESSY */
    Shark = 0x0C,   /* ANIMAL_SHARK */
    Wildbear = 0x0D,   /* ANIMAL_WILDBEAR */
    Wolf = 0x0E,   /* ANIMAL_WOLF */
    Fish = 0x0F,   /* ANIMAL_FISH */
    Rabbit2 = 0x10,   /* ANIMAL_RABBIT2 */
    Bull = 0x11,   /* ANIMAL_BULL */
};

}

#endif
