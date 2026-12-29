/* exe 0x005F91A0: five indices of the offset table, read by CTilingBlock (0x14 bytes) */
static constexpr uint32_t kNeighbourSlotIndices[5] = {
    0x00000007u, 0x00000008u, 0x00000009u, 0x00000011u, 0x00000012u,
};

/* exe 0x005F91B4: the six neighbour deltas of the walk queue, read by TileWalkQueue (6 entries) */
static constexpr int32_t kWalkDeltas[6] = {
    1, 33, 32, -1, -33, -32,
};
