/* TerrainColourTable.cpp - 0x18C11320 (rebuilt). The listing stores the bytes one by one; the types it leaves out are
 * black. The 555 channels are the original's x87 products with 31/255, rounded to nearest. */
#include <string.h>
#include "engine/gfxengine/TerrainColourTable.hpp"

namespace engine::gfxengine {

namespace {

struct Entry {
    uint8_t type;
    uint8_t colour[3]; /* in the order of the bytes: the first one ends in bits 10..14 */
};

const Entry kColours[] = {
    {  0, {  0,  85, 110}},
    {  1, {  0,  76, 101}},
    {  2, {  0,  67,  92}},
    {  3, {  0,  58,  83}},
    {  4, {  0,  49,  74}},
    {  5, {  0,  40,  65}},
    {  6, {  0,  31,  54}},
    {  7, {  0,  22,  47}},
    {  8, {100,  90,  50}},
    { 16, {  0, 100,   0}},
    { 17, { 10,  80,  10}},
    { 18, { 30, 100,  70}},
    { 20, { 50,  80,   0}},
    { 21, { 30,  80,   0}},
    { 23, { 20,  70,  40}},
    { 24, { 40,  80,  20}},
    { 25, { 60, 100,  30}},
    { 28, { 98,  90,  90}},
    { 29, { 70,  60,  60}},
    { 32, { 40,  40,  30}},
    { 33, { 20,  60,  20}},
    { 35, { 65,  70,  65}},
    { 48, {100,  90,  50}},
    { 64, {100,  70,   0}},
    { 65, { 80,  70,   0}},
    { 80, { 60,   0,   0}},
    { 81, { 40,  50,   0}},
    { 96, { 50,  70, 100}},
    { 97, { 50,  80, 100}},
    { 98, { 60,  70, 100}},
    { 99, { 50,  50, 100}},
    {128, { 88,  92,  98}},
    {129, { 76,  80,  82}},
    {144, { 40,  25,  55}},
    {145, { 30,  45,  50}},
};

inline uint32_t To5Bits(uint8_t value) { return (value * 31u + 127u) / 255u; }

} /* namespace */

void TerrainColourTable::Construct()
{
    memset(this, 0, sizeof *this);
    for (const Entry &entry : kColours)
        memcpy(&colours[entry.type], entry.colour, sizeof entry.colour);
    for (uint32_t i = 0; i < kTypeCount; i++) {
        uint8_t c[3];
        memcpy(c, &colours[i], sizeof c);
        packed[i] = static_cast<uint16_t>((To5Bits(c[0]) << 10) | (To5Bits(c[1]) << 5) | To5Bits(c[2]));
    }
}

} /* namespace engine::gfxengine */
