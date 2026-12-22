/* game/BuildingKind.hpp - BuildingKind: the building ids of the game. Ids 0x00 to 0x52 of the table. The numbers and names are those of
   the {id, name} tables the exe keeps for its script engine. */
#ifndef S4R_BUILDINGKIND_HPP
#define S4R_BUILDINGKIND_HPP

#include "msvc6.h"

namespace game::simulation {

enum class BuildingKind : uint16_t {
    No_building = 0x00,   /* BUILDING_NO_BUILDING */
    Woodcutterhut = 0x01,   /* BUILDING_WOODCUTTERHUT */
    Foresterhut = 0x02,   /* BUILDING_FORESTERHUT */
    Sawmill = 0x03,   /* BUILDING_SAWMILL */
    Stonecutterhut = 0x04,   /* BUILDING_STONECUTTERHUT */
    Waterworkhut = 0x05,   /* BUILDING_WATERWORKHUT */
    Fisherhut = 0x06,   /* BUILDING_FISHERHUT */
    Hunterhut = 0x07,   /* BUILDING_HUNTERHUT */
    Slaughterhouse = 0x08,   /* BUILDING_SLAUGHTERHOUSE */
    Mill = 0x09,   /* BUILDING_MILL */
    Bakery = 0x0A,   /* BUILDING_BAKERY */
    Grainfarm = 0x0B,   /* BUILDING_GRAINFARM */
    Animalranch = 0x0C,   /* BUILDING_ANIMALRANCH */
    Donkeyranch = 0x0D,   /* BUILDING_DONKEYRANCH */
    Stonemine = 0x0E,   /* BUILDING_STONEMINE */
    Ironmine = 0x0F,   /* BUILDING_IRONMINE */
    Goldmine = 0x10,   /* BUILDING_GOLDMINE */
    Coalmine = 0x11,   /* BUILDING_COALMINE */
    Sulfurmine = 0x12,   /* BUILDING_SULFURMINE */
    Smeltgold = 0x13,   /* BUILDING_SMELTGOLD */
    Smeltiron = 0x14,   /* BUILDING_SMELTIRON */
    Toolsmith = 0x15,   /* BUILDING_TOOLSMITH */
    Weaponsmith = 0x16,   /* BUILDING_WEAPONSMITH */
    Vehiclehall = 0x17,   /* BUILDING_VEHICLEHALL */
    Barracks = 0x18,   /* BUILDING_BARRACKS */
    Charcoalmaker = 0x19,   /* BUILDING_CHARCOALMAKER */
    Trainingcenter = 0x1A,   /* BUILDING_TRAININGCENTER */
    Healerhut = 0x1B,   /* BUILDING_HEALERHUT */
    Ammomakerhut = 0x1C,   /* BUILDING_AMMOMAKERHUT */
    Gunpowdermakerhut = 0x1D,   /* BUILDING_GUNPOWDERMAKERHUT */
    Landscapemakerhut = 0x1E,   /* BUILDING_LANDSCAPEMAKERHUT */
    Shipyard = 0x1F,   /* BUILDING_SHIPYARD */
    Port = 0x20,   /* BUILDING_PORT */
    Marketplace = 0x21,   /* BUILDING_MARKETPLACE */
    Storagearea = 0x22,   /* BUILDING_STORAGEAREA */
    Vinyard = 0x23,   /* BUILDING_VINYARD */
    Agavefarmerhut = 0x24,   /* BUILDING_AGAVEFARMERHUT */
    Tequilamakerhut = 0x25,   /* BUILDING_TEQUILAMAKERHUT */
    Beekeeperhut = 0x26,   /* BUILDING_BEEKEEPERHUT */
    Meadmakerhut = 0x27,   /* BUILDING_MEADMAKERHUT */
    Residencesmall = 0x28,   /* BUILDING_RESIDENCESMALL */
    Residencemedium = 0x29,   /* BUILDING_RESIDENCEMEDIUM */
    Residencebig = 0x2A,   /* BUILDING_RESIDENCEBIG */
    Smalltemple = 0x2B,   /* BUILDING_SMALLTEMPLE */
    Bigtemple = 0x2C,   /* BUILDING_BIGTEMPLE */
    Lookouttower = 0x2D,   /* BUILDING_LOOKOUTTOWER */
    Guardtowersmall = 0x2E,   /* BUILDING_GUARDTOWERSMALL */
    Guardtowerbig = 0x2F,   /* BUILDING_GUARDTOWERBIG */
    Castle = 0x30,   /* BUILDING_CASTLE */
    Mushroomfarm = 0x31,   /* BUILDING_MUSHROOMFARM */
    Darktemple = 0x32,   /* BUILDING_DARKTEMPLE */
    Fortress = 0x33,   /* BUILDING_FORTRESS */
    Porta = 0x34,   /* BUILDING_PORTA */
    Portb = 0x35,   /* BUILDING_PORTB */
    Portc = 0x36,   /* BUILDING_PORTC */
    Portd = 0x37,   /* BUILDING_PORTD */
    Porte = 0x38,   /* BUILDING_PORTE */
    Portf = 0x39,   /* BUILDING_PORTF */
    Shipyarda = 0x3A,   /* BUILDING_SHIPYARDA */
    Shipyardb = 0x3B,   /* BUILDING_SHIPYARDB */
    Shipyardc = 0x3C,   /* BUILDING_SHIPYARDC */
    Shipyardd = 0x3D,   /* BUILDING_SHIPYARDD */
    Shipyarde = 0x3E,   /* BUILDING_SHIPYARDE */
    Shipyardf = 0x3F,   /* BUILDING_SHIPYARDF */
    Eyecatcher01 = 0x40,   /* BUILDING_EYECATCHER01 */
    Eyecatcher02 = 0x41,   /* BUILDING_EYECATCHER02 */
    Eyecatcher03 = 0x42,   /* BUILDING_EYECATCHER03 */
    Eyecatcher04 = 0x43,   /* BUILDING_EYECATCHER04 */
    Eyecatcher05 = 0x44,   /* BUILDING_EYECATCHER05 */
    Eyecatcher06 = 0x45,   /* BUILDING_EYECATCHER06 */
    Eyecatcher07 = 0x46,   /* BUILDING_EYECATCHER07 */
    Eyecatcher08 = 0x47,   /* BUILDING_EYECATCHER08 */
    Eyecatcher09 = 0x48,   /* BUILDING_EYECATCHER09 */
    Eyecatcher10 = 0x49,   /* BUILDING_EYECATCHER10 */
    Eyecatcher11 = 0x4A,   /* BUILDING_EYECATCHER11 */
    Eyecatcher12 = 0x4B,   /* BUILDING_EYECATCHER12 */
    Shipyardg = 0x4C,   /* BUILDING_SHIPYARDG */
    Shipyardh = 0x4D,   /* BUILDING_SHIPYARDH */
    Portg = 0x4E,   /* BUILDING_PORTG */
    Porth = 0x4F,   /* BUILDING_PORTH */
    Manacopterhall = 0x50,   /* BUILDING_MANACOPTERHALL */
    Sunfloweroilmakerhut = 0x51,   /* BUILDING_SUNFLOWEROILMAKERHUT */
    Sunflowerfarmerhut = 0x52,   /* BUILDING_SUNFLOWERFARMERHUT */
};

}

#endif
