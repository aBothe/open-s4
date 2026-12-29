/* game/statistics/CStatisticCurve.hpp - one curve of the statistic graphs (CLocalStatisticGraph, CPlayerStatisticGraph). Not an object of
   the original: the three graph bodies (0x5687D0, 0x569E20, 0x56B600) each contain the same code inline, once per data table; this class
   holds what differs between those copies. The values are a ring buffer of the statistics archive (CStatisticArchive). */
#ifndef S4R_CSTATISTICCURVE_HPP
#define S4R_CSTATISTICCURVE_HPP

#include <stdint.h>

namespace game::statistics {

class CStatisticCurve {
public:
    /* where the curve's values come from (read again at every use, as in the original) */
    const int32_t *table;      /* an archive table: [player][series 0..48][16 samples] */
    const int32_t *newest;     /* the index of the newest sample */
    const int32_t *samples;    /* the samples per series */
    const int32_t *series;     /* the series shown */
    int32_t        row;        /* player * 49 */
    /* where the curve goes */
    const int32_t *labelColumn;/* the column (15..0) at which the value is written and marked with a vertical line */
    const float   *xScale;
    float         *yScale;
    const float   *height;     /* the image height (179.0) */
    const void    *plotProc;   /* the LineDDA callback of the graph */
    int            dialog;
    const int32_t *labelCtrl;  /* the control that shows the value */
    uint32_t       color;
    uint32_t       white;
    int32_t       *largest;    /* the largest value seen, kept up to date (signed) */

    /* Draws the curve. When labelFirst is set the newest value is written to the label before the first point. When fit is not null,
       *yScale becomes (height - 1) / *fit first. */
    void Draw(bool labelFirst, const float *fit);

    /* the axis marks of a graph (0x568700, 0x569D50, 0x56B530; the same body with other constants): grey lines every 20 pixels
       through LineDDA with the callback plot. width and height are the floats of the graph's image (299.0 and 179.0). */
    static void DrawAxisMarks(float width, float height, const void *plot);

private:
    int32_t Value(int32_t sample) const { return table[(row + *series) * 16 + sample]; }
    int32_t ValueY(int32_t value) const;
    int32_t ColumnX(int32_t column) const;
    void    WriteLabel(int32_t value) const;
    void    Line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t lineColor) const;
    void    Point(int32_t sample, int32_t column, int32_t &prevX, int32_t &prevY);
};

} /* namespace game::statistics */

#endif
