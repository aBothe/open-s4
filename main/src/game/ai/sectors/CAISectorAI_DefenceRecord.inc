/* exe 0x005F62D8: the inner ring, 8 (dx, dy) pairs, read by TallyRing (count 8) */
static constexpr int32_t kInnerRing[16] = {
    -1, -1, 0, -1, 1, -1, -1, 0,
    1, 0, -1, 1, 0, 1, 1, 1,
};

/* exe 0x005F6318: the outer ring, 16 (dx, dy) pairs, read by TallyRing (count 16) */
static constexpr int32_t kOuterRing[32] = {
    -2, -2, -1, -2, 0, -2, 1, -2,
    2, -2, -2, -1, 2, -1, -2, 0,
    2, 0, -2, 1, 2, 1, -2, 2,
    -1, 2, 0, 2, 1, 2, 2, 2,
};
