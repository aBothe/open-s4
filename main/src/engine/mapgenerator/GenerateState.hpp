/*
 * GenerateState.hpp - the locals of GenerateRandomMap (0x1A8042B0) that the parts of the port share. The listing keeps them
 * in the frame at F + n (F = the esp after the prologue's push ebx); the names below are the variables that hold them.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_GENERATESTATE_HPP
#define S4R_ENGINE_MAPGENERATOR_GENERATESTATE_HPP

#include <stdint.h>

namespace engine {
namespace mapgenerator {

class GenerateState {
public:
    int32_t Side;      /* W: the side of the scan grid (MapGenGrid::Side()), F+0x14 */
    int32_t CellCount; /* W * W: the number of scan cells, F+0x2C */
    int32_t Radius;    /* R = (int)(Scale * 0.5f), F+0x20 (the slot is reused after the first scans) */
};

} /* namespace mapgenerator */
} /* namespace engine */

#endif
