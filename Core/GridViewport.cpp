#include "GridViewport.h"
#include <algorithm>
#include <cmath>

namespace articulus {

const int GridViewport::kDefaultGridSize;

GridViewport::GridViewport(int gridSize, double borderCells)
    : _gridSize(gridSize)
    , _borderCells(borderCells)
    , _cellSpacing(1.0)
    , _originX(0.0)
    , _originY(0.0)
{
}

void GridViewport::updateCanvasSize(unsigned int width, unsigned int height)
{
    if (width == 0 || height == 0 || _gridSize <= 1) {
        return;
    }

    const double w = static_cast<double>(width);
    const double h = static_cast<double>(height);
    const double minSpan = std::min(w, h);
    const double totalLogicalSpan = static_cast<double>(_gridSize - 1) + 2.0 * _borderCells;

    _cellSpacing = minSpan / totalLogicalSpan;

    const double gridPixelSpan = static_cast<double>(_gridSize - 1) * _cellSpacing;
    _originX = 0.5 * (w - gridPixelSpan);
    _originY = 0.5 * (h - gridPixelSpan);
}

Point2D GridViewport::canvasToGrid(double pixelX, double pixelY) const
{
    if (_cellSpacing <= 0.0) {
        return Point2D(0.0, 0.0);
    }
    return Point2D((pixelX - _originX) / _cellSpacing,
                   (pixelY - _originY) / _cellSpacing);
}

Point2D GridViewport::gridToCanvas(const Point2D& gridPoint) const
{
    return Point2D(_originX + gridPoint.x * _cellSpacing,
                   _originY + gridPoint.y * _cellSpacing);
}

Point2D GridViewport::gridCellToCanvas(int col, int row) const
{
    return gridToCanvas(Point2D(static_cast<double>(col), static_cast<double>(row)));
}

double GridViewport::gridLengthToCanvas(double logicalLength) const
{
    return logicalLength * _cellSpacing;
}

double GridViewport::canvasLengthToGrid(double pixelLength) const
{
    if (_cellSpacing <= 0.0) {
        return 0.0;
    }
    return pixelLength / _cellSpacing;
}

bool GridViewport::hitTestGridPoint(double pixelX,
                                    double pixelY,
                                    GridCoord& outCoord,
                                    double maxLogicalDistance) const
{
    const Point2D logical = canvasToGrid(pixelX, pixelY);
    const int nearestCol = static_cast<int>(std::floor(logical.x + 0.5));
    const int nearestRow = static_cast<int>(std::floor(logical.y + 0.5));

    if (nearestCol < 0 || nearestCol >= _gridSize ||
        nearestRow < 0 || nearestRow >= _gridSize) {
        return false;
    }

    const Point2D cellCenter(static_cast<double>(nearestCol), static_cast<double>(nearestRow));
    if (logical.distanceTo(cellCenter) <= maxLogicalDistance) {
        outCoord = GridCoord(nearestCol, nearestRow);
        return true;
    }
    return false;
}

} // namespace articulus
