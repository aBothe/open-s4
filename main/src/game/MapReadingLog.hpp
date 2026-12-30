/* game/MapReadingLog.hpp - test log of what the map reader returns for the map just opened (not part of the original).
 * With S4REBUILD_MAPLOG=1 every open writes the results of all queries to S4Rebuild.log, the strings and the preview as
 * checksums, so that two builds can be compared line by line. */
#ifndef S4R_GAME_MAPREADINGLOG_HPP
#define S4R_GAME_MAPREADINGLOG_HPP

namespace game {

class MapReadingLog {
public:
    static void AfterOpen(const wchar_t *path, int withPreview, int mapId, int error);
};

}

#endif
