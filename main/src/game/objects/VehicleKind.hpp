/* game/objects/VehicleKind.hpp - VehicleKind: ObjectBase::type of a vehicle (kind 2 or 4). Numbers and names of the {id, name} table in 0x5D41B8. */
#ifndef S4R_GAME_OBJECTS_VEHICLEKIND_HPP
#define S4R_GAME_OBJECTS_VEHICLEKIND_HPP

#include <stdint.h>

namespace game::simulation {

enum class VehicleKind : uint16_t {
    No_vehicle = 0x00,   /* VEHICLE_NO_VEHICLE */
    Warship = 0x01,   /* VEHICLE_WARSHIP */
    Ferry = 0x02,   /* VEHICLE_FERRY */
    Transportship = 0x03,   /* VEHICLE_TRANSPORTSHIP */
    Warmachine = 0x04,   /* VEHICLE_WARMACHINE */
    Cart = 0x05,   /* VEHICLE_CART */
};

}

#endif
