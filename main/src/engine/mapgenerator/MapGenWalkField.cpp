/*
 * MapGenWalkField.cpp - the constructor (0x1A806080) of MapGenWalkField.
 */
#include "engine/mapgenerator/MapGenWalkField.hpp"
#include "engine/mapgenerator/MapGenCellMap.hpp"

namespace engine {
namespace mapgenerator {

/* 0x1A806080 (thiscall, ret 8): push eax(arg2); push ecx(arg1); call 0x1A801000 with (size = arg1, extent = arg2);
 * mov [esi],0x1A8080D8; mov eax,esi; ret 8 */
MapGenWalkField *MapGenWalkField::Construct(int32_t size, int32_t extent)
{
    CellField::Construct(size, extent);
    return this;
}

} /* namespace mapgenerator */
} /* namespace engine */
