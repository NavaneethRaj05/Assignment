#ifndef CORE_GRID_STATE_H
#define CORE_GRID_STATE_H

#include "Point2D.h"
#include <vector>

namespace articulus {

//! State of an individual lattice point in the N x N grid.
enum class GridPointState
{
    Gray = 0,
    Blue = 1
};

//! Owns the discrete N x N grid point states without coupling to rendering.
class GridState
{
public:
    explicit GridState(int gridSize = 20);

    int size() const { return _gridSize; }

    //! Reset all grid points to Gray.
    void reset();

    bool isValid(int col, int row) const;
    GridPointState get(int col, int row) const;
    void set(int col, int row, GridPointState state);
    void toggle(int col, int row);

    //! Return logical grid coordinates (col, row) of every Blue point.
    std::vector<Point2D> collectBluePoints() const;

    //! Count currently highlighted Blue points.
    int countBluePoints() const;

private:
    int index(int col, int row) const { return row * _gridSize + col; }

    int _gridSize;
    std::vector<GridPointState> _cells;
};

} // namespace articulus

#endif // CORE_GRID_STATE_H
