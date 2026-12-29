/* game/objects/SettlerKind.hpp - SettlerKind: ObjectBase::type of a settler. Numbers and names of the {id, name} table at 0x5C8390. */
#ifndef S4R_GAME_OBJECTS_SETTLERKIND_HPP
#define S4R_GAME_OBJECTS_SETTLERKIND_HPP

#include <stdint.h>

namespace game::simulation {

enum class SettlerKind : uint16_t {
    No_settler = 0x00,   /* SETTLER_NO_SETTLER */
    Carrier = 0x01,   /* SETTLER_CARRIER */
    Digger = 0x02,   /* SETTLER_DIGGER */
    Builder = 0x03,   /* SETTLER_BUILDER */
    Woodcutter = 0x04,   /* SETTLER_WOODCUTTER */
    Stonecutter = 0x05,   /* SETTLER_STONECUTTER */
    Forester = 0x06,   /* SETTLER_FORESTER */
    Farmergrain = 0x07,   /* SETTLER_FARMERGRAIN */
    Farmeranimals = 0x08,   /* SETTLER_FARMERANIMALS */
    Fisher = 0x09,   /* SETTLER_FISHER */
    Waterworker = 0x0A,   /* SETTLER_WATERWORKER */
    Hunter = 0x0B,   /* SETTLER_HUNTER */
    Sawmillworker = 0x0C,   /* SETTLER_SAWMILLWORKER */
    Smelter = 0x0D,   /* SETTLER_SMELTER */
    Mineworker = 0x0E,   /* SETTLER_MINEWORKER */
    Smith = 0x0F,   /* SETTLER_SMITH */
    Miller = 0x10,   /* SETTLER_MILLER */
    Baker = 0x11,   /* SETTLER_BAKER */
    Butcher = 0x12,   /* SETTLER_BUTCHER */
    Shipyardworker = 0x13,   /* SETTLER_SHIPYARDWORKER */
    Healer = 0x14,   /* SETTLER_HEALER */
    Charcoalmaker = 0x15,   /* SETTLER_CHARCOALMAKER */
    Ammomaker = 0x16,   /* SETTLER_AMMOMAKER */
    Vehiclemaker = 0x17,   /* SETTLER_VEHICLEMAKER */
    Vintner = 0x18,   /* SETTLER_VINTNER */
    Beekeeper = 0x19,   /* SETTLER_BEEKEEPER */
    Meadmaker = 0x1A,   /* SETTLER_MEADMAKER */
    Agavefarmer = 0x1B,   /* SETTLER_AGAVEFARMER */
    Tequilamaker = 0x1C,   /* SETTLER_TEQUILAMAKER */
    Swordsman_01 = 0x1D,   /* SETTLER_SWORDSMAN_01 */
    Swordsman_02 = 0x1E,   /* SETTLER_SWORDSMAN_02 */
    Swordsman_03 = 0x1F,   /* SETTLER_SWORDSMAN_03 */
    Bowman_01 = 0x20,   /* SETTLER_BOWMAN_01 */
    Bowman_02 = 0x21,   /* SETTLER_BOWMAN_02 */
    Bowman_03 = 0x22,   /* SETTLER_BOWMAN_03 */
    Medic_01 = 0x23,   /* SETTLER_MEDIC_01 */
    Medic_02 = 0x24,   /* SETTLER_MEDIC_02 */
    Medic_03 = 0x25,   /* SETTLER_MEDIC_03 */
    Axewarrior_01 = 0x26,   /* SETTLER_AXEWARRIOR_01 */
    Axewarrior_02 = 0x27,   /* SETTLER_AXEWARRIOR_02 */
    Axewarrior_03 = 0x28,   /* SETTLER_AXEWARRIOR_03 */
    Blowgunwarrior_01 = 0x29,   /* SETTLER_BLOWGUNWARRIOR_01 */
    Blowgunwarrior_02 = 0x2A,   /* SETTLER_BLOWGUNWARRIOR_02 */
    Blowgunwarrior_03 = 0x2B,   /* SETTLER_BLOWGUNWARRIOR_03 */
    Squadleader = 0x2C,   /* SETTLER_SQUADLEADER */
    Priest = 0x2D,   /* SETTLER_PRIEST */
    Saboteur = 0x2E,   /* SETTLER_SABOTEUR */
    Pioneer = 0x2F,   /* SETTLER_PIONEER */
    Thief = 0x30,   /* SETTLER_THIEF */
    Geologist = 0x31,   /* SETTLER_GEOLOGIST */
    Gardener = 0x32,   /* SETTLER_GARDENER */
    Landscaper = 0x33,   /* SETTLER_LANDSCAPER */
    Darkgardener = 0x34,   /* SETTLER_DARKGARDENER */
    Mushroomfarmer = 0x35,   /* SETTLER_MUSHROOMFARMER */
    Shaman = 0x36,   /* SETTLER_SHAMAN */
    Slaved_settler = 0x37,   /* SETTLER_SLAVED_SETTLER */
    Temple_servant = 0x38,   /* SETTLER_TEMPLE_SERVANT */
    Angel_01 = 0x39,   /* SETTLER_ANGEL_01 */
    Angel_02 = 0x3A,   /* SETTLER_ANGEL_02 */
    Angel_03 = 0x3B,   /* SETTLER_ANGEL_03 */
    Donkey = 0x3C,   /* SETTLER_DONKEY */
    Backpackcatapultist_01 = 0x3D,   /* SETTLER_BACKPACKCATAPULTIST_01 */
    Backpackcatapultist_02 = 0x3E,   /* SETTLER_BACKPACKCATAPULTIST_02 */
    Backpackcatapultist_03 = 0x3F,   /* SETTLER_BACKPACKCATAPULTIST_03 */
    Sunflowerfarmer = 0x40,   /* SETTLER_SUNFLOWERFARMER */
    Sunfloweroilmaker = 0x41,   /* SETTLER_SUNFLOWEROILMAKER */
    Manacoptermaster = 0x42,   /* SETTLER_MANACOPTERMASTER */
    Door = 0x45,   /* the door of a military building (CSettler::Create); no name in the table */
};

}

#endif
