/* util/MapFileNameFormats.hpp - MapFileNameFormats (name is a guess): the global printf formats of the map file names, built by
   util/MapFormatInitialisers.cpp (0x7B8770, 0x7B8968 and 0x7B8930 in the exe). */
#ifndef S4R_MAPFILENAMEFORMATS_HPP
#define S4R_MAPFILENAMEFORMATS_HPP

#include "msvc6.h"

namespace util {

struct MapFileNameFormats {
    /* one format per race: roman, viking, maya, trojan */
    static inline msvc6::MsvcString missionCd2[4]{};
    static inline msvc6::MsvcString missionCd3[4]{};
    static inline msvc6::MsvcString tutorial{};
};

} // namespace util

#endif
