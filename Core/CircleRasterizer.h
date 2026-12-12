#ifndef CORE_CIRCLE_RASTERIZER_H
#define CORE_CIRCLE_RASTERIZER_H

#include "Point2D.h"
#include <vector>

namespace articulus {

//! Result of rasterizing a continuous circle onto an N x N integer lattice.
struct RasterizedCircle
{
    std::vector<GridCoord> points;
    bool hasBoundingCircles;
    double innerRadius;
    double outerRadius;

    RasterizedCircle()
        : hasBoundingCircles(false)
        , innerRadius(0.0)
        , outerRadius(0.0)
    {
    }
};

//! Rasterizes a continuous circle (center, radius) in logical grid coordinates onto
//! an N x N lattice using a radial Voronoi band criterion and O(R) row-interval pruning.
class CircleRasterizer
{
public:
    static RasterizedCircle rasterize(const Point2D& center,
                                      double radius,
                                      int gridSize = 20,
                                      double radialHalfWidth = 0.5);
};

} // namespace articulus

#endif // CORE_CIRCLE_RASTERIZER_H
