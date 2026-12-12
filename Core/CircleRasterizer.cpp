#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace articulus {

namespace {

const double kBoundaryEpsilon = 1e-12;

void evaluateColumnSpan(int row,
                        int colStart,
                        int colEnd,
                        const Point2D& center,
                        double radius,
                        double radialHalfWidth,
                        RasterizedCircle& result)
{
    const double dy = static_cast<double>(row) - center.y;
    const double dy2 = dy * dy;

    for (int col = colStart; col <= colEnd; ++col) {
        const double dx = static_cast<double>(col) - center.x;
        const double dist = std::sqrt(dx * dx + dy2);
        if (std::abs(dist - radius) <= radialHalfWidth + kBoundaryEpsilon) {
            result.points.push_back(GridCoord(col, row));
            result.innerRadius = std::min(result.innerRadius, dist);
            result.outerRadius = std::max(result.outerRadius, dist);
        }
    }
}

} // namespace

RasterizedCircle CircleRasterizer::rasterize(const Point2D& center,
                                             double radius,
                                             int gridSize,
                                             double radialHalfWidth)
{
    RasterizedCircle result;
    if (gridSize <= 0 || radius < 0.0 || radialHalfWidth <= 0.0) {
        return result;
    }

    result.innerRadius = std::numeric_limits<double>::max();
    result.outerRadius = 0.0;

    const double outerR = radius + radialHalfWidth;
    const double outerR2 = outerR * outerR;
    const bool hasInnerHole = (radius > radialHalfWidth);
    const double innerR = hasInnerHole ? (radius - radialHalfWidth) : 0.0;
    const double innerR2 = innerR * innerR;

    const int rowMin = std::max(0, static_cast<int>(std::ceil(center.y - outerR - kBoundaryEpsilon)));
    const int rowMax = std::min(gridSize - 1, static_cast<int>(std::floor(center.y + outerR + kBoundaryEpsilon)));

    // Scan only rows and column intervals intersecting the radial annulus [R - 0.5, R + 0.5],
    // skipping interior lattice points in O(1) per row.
    for (int row = rowMin; row <= rowMax; ++row) {
        const double dy = static_cast<double>(row) - center.y;
        const double dy2 = dy * dy;
        const double dxOutSq = outerR2 - dy2;
        if (dxOutSq < -kBoundaryEpsilon) {
            continue;
        }
        const double dxOut = std::sqrt(std::max(0.0, dxOutSq));
        const int colOutMin = std::max(0, static_cast<int>(std::ceil(center.x - dxOut - kBoundaryEpsilon)));
        const int colOutMax = std::min(gridSize - 1, static_cast<int>(std::floor(center.x + dxOut + kBoundaryEpsilon)));
        if (colOutMin > colOutMax) {
            continue;
        }

        if (hasInnerHole && dy2 < innerR2) {
            const double dxIn = std::sqrt(std::max(0.0, innerR2 - dy2));
            const int leftEnd = std::min(colOutMax, static_cast<int>(std::floor(center.x - dxIn + kBoundaryEpsilon)));
            const int rightStart = std::max(colOutMin, static_cast<int>(std::ceil(center.x + dxIn - kBoundaryEpsilon)));

            if (colOutMin <= leftEnd) {
                evaluateColumnSpan(row, colOutMin, leftEnd, center, radius, radialHalfWidth, result);
            }
            const int nonOverlappingRightStart = std::max(rightStart, leftEnd + 1);
            if (nonOverlappingRightStart <= colOutMax) {
                evaluateColumnSpan(row, nonOverlappingRightStart, colOutMax, center, radius, radialHalfWidth, result);
            }
        } else {
            evaluateColumnSpan(row, colOutMin, colOutMax, center, radius, radialHalfWidth, result);
        }
    }

    // Fallback for tiny circles (e.g., user clicked without dragging) centered inside/near the grid:
    // select the closest lattice point(s) minimizing |dist - R|.
    if (result.points.empty() &&
        center.x >= -1.0 && center.x <= static_cast<double>(gridSize) &&
        center.y >= -1.0 && center.y <= static_cast<double>(gridSize)) {
        const int nearCol = std::max(0, std::min(gridSize - 1, static_cast<int>(std::floor(center.x + 0.5))));
        const int nearRow = std::max(0, std::min(gridSize - 1, static_cast<int>(std::floor(center.y + 0.5))));

        double bestGap = std::numeric_limits<double>::max();
        for (int r = std::max(0, nearRow - 1); r <= std::min(gridSize - 1, nearRow + 1); ++r) {
            for (int c = std::max(0, nearCol - 1); c <= std::min(gridSize - 1, nearCol + 1); ++c) {
                const double dist = center.distanceTo(Point2D(static_cast<double>(c), static_cast<double>(r)));
                const double gap = std::abs(dist - radius);
                if (gap + 1e-9 < bestGap) {
                    bestGap = gap;
                    result.points.clear();
                    result.points.push_back(GridCoord(c, r));
                    result.innerRadius = dist;
                    result.outerRadius = dist;
                } else if (std::abs(gap - bestGap) <= 1e-9) {
                    result.points.push_back(GridCoord(c, r));
                    result.innerRadius = std::min(result.innerRadius, dist);
                    result.outerRadius = std::max(result.outerRadius, dist);
                }
            }
        }
    }

    if (!result.points.empty()) {
        result.hasBoundingCircles = true;
    } else {
        result.innerRadius = 0.0;
        result.outerRadius = 0.0;
    }

    return result;
}

} // namespace articulus
