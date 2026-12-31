/* VehicleKinds.hpp - the groups of the vehicle kinds among the entries of ToolEntryList6. */
#pragma once

#include <stdint.h>

#include "game/MapVehicleKind.hpp"

namespace editor {
namespace tools {

inline bool IsShipKind(int32_t kind) {
    return kind >= static_cast<int32_t>(game::MapVehicleKind::Warship) &&
           kind <= static_cast<int32_t>(game::MapVehicleKind::Transportship);
}

/* the original has only the war machine here */
inline bool IsLandVehicleKind(int32_t kind) {
    return kind >= static_cast<int32_t>(game::MapVehicleKind::Warmachine) &&
           kind <= static_cast<int32_t>(game::MapVehicleKind::Cart);
}

} // namespace tools
} // namespace editor
