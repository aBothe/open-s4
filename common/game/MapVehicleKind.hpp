/* game/MapVehicleKind.hpp - the kind byte of a vehicle among the settler records of a map: kMapVehicleKindBase plus the
 * game's VehicleKind. Kinds below the base are settlers. */
#pragma once

#include <stdint.h>

namespace game {

constexpr uint32_t kMapVehicleKindBase = 200;

enum class MapVehicleKind : uint8_t {
    Warship = 201,
    Ferry = 202,
    Transportship = 203,
    Warmachine = 204,
    Cart = 205,
};

} // namespace game
