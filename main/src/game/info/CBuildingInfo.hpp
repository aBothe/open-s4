/* game/info/CBuildingInfo.hpp - the intermediate base of the building info records (RTTI .?AVCBuildingInfo@@, between
   CInfoExchange and the ten building records: CBarracksInfo, CPortInfo, CBuildingInfoEx and the others). The original's
   building records share no data here; each record declares its own fields. No code of its own (abstract: GetSize and
   TypeId come from the records; Reset is the base's). Namespace game::info. */
#ifndef S4R_CBUILDINGINFO_HPP
#define S4R_CBUILDINGINFO_HPP

#include "msvc6.h"
#include "game/info/CInfoExchange.hpp"

namespace game::info {

class CBuildingInfo : public CInfoExchange {
};

} /* namespace game::info */

#endif
