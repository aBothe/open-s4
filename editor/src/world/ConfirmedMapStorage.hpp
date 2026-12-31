/* ConfirmedMapStorage.hpp - the 24 bytes at 0x457188: the map's general information (the chunk of type 1 in a map file) and
 * the confirmed map settings are the same bytes in the original, so both views share this storage. The initial value is
 * the one the file holds (map type 1, 8 players, 2 start resources). Reading the other view of the union is what the
 * original does with its bytes. */
#pragma once

#include "mainwindow/MapSettings.hpp"
#include "world/MapGeneralInformation.hpp"

namespace editor::world {

union ConfirmedMapStorage {
    MapGeneralInformation general;
    mainwindow::MapSettings settings;
};

inline ConfirmedMapStorage &ConfirmedMapStorageInstance() {
    static ConfirmedMapStorage storage = {MapGeneralInformation{1, 8, 2, 0, 0, 0}};
    return storage;
}

} // namespace editor::world
