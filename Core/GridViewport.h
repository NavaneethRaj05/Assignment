#ifndef CORE_GRID_VIEWPORT_H
#define CORE_GRID_VIEWPORT_H

#include "Point2D.h"

namespace articulus {

//! Maps cleanly between logical N x N grid coordinates [0, N-1]^2 and canvas pixel space.
//! Uses an isotropic (uniform) scale factor centered in the window so circles remain true
//! circles in both logical and pixel spaces even after non-square window resizing.
class GridViewport
{
public:
    static const int kDefaultGridSize = 20;

    explicit GridViewport(int gridSize = kDefaultGridSize, double borderCells = 1.0);

    //! Recompute mapping parameters whenever the canvas dimensions change.
    void updateCanvasSize(unsigned int width, unsigned int height);

    int gridSize() const { return _gridSize; }
    double cellSpacing() const { return _cellSpacing; }
    double originX() const { return _originX; }
    double originY() const { return _originY; }

    //! Convert canvas pixel coordinates (top-left origin) to continuous logical grid coordinates.
    Point2D canvasToGrid(double pixelX, double pixelY) const;

    //! Convert continuous logical grid coordinates to canvas pixel coordinates (top-left origin).
    Point2D gridToCanvas(const Point2D& gridPoint) const;

    //! Convert discrete grid cell indices to canvas pixel coordinates.
    Point2D gridCellToCanvas(int col, int row) const;

    //! Scale a scalar distance in logical grid units into canvas pixels.
    double gridLengthToCanvas(double logicalLength) const;

    //! Scale a scalar distance in canvas pixels into logical grid units.
    double canvasLengthToGrid(double pixelLength) const;

    //! Find the grid point hit by a canvas click, if within maxLogicalDistance of its center.
    bool hitTestGridPoint(double pixelX,
                          double pixelY,
                          GridCoord& outCoord,
                          double maxLogicalDistance = 0.45) const;

private:
    int _gridSize;
    double _borderCells;
    double _cellSpacing;
    double _originX;
    double _originY;
};

} // namespace articulus

#endif // CORE_GRID_VIEWPORT_H
