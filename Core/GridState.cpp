#include "GridState.h"
#include <algorithm>

namespace articulus {

GridState::GridState(int gridSize)
    : _gridSize(gridSize)
    , _cells(static_cast<std::size_t>(gridSize * gridSize), GridPointState::Gray)
{
}

void GridState::reset()
{
    std::fill(_cells.begin(), _cells.end(), GridPointState::Gray);
}

bool GridState::isValid(int col, int row) const
{
    return col >= 0 && col < _gridSize && row >= 0 && row < _gridSize;
}

GridPointState GridState::get(int col, int row) const
{
    if (!isValid(col, row)) {
        return GridPointState::Gray;
    }
    return _cells[static_cast<std::size_t>(index(col, row))];
}

void GridState::set(int col, int row, GridPointState state)
{
    if (isValid(col, row)) {
        _cells[static_cast<std::size_t>(index(col, row))] = state;
    }
}

void GridState::toggle(int col, int row)
{
    if (!isValid(col, row)) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(index(col, row));
    _cells[idx] = (_cells[idx] == GridPointState::Gray)
                      ? GridPointState::Blue
                      : GridPointState::Gray;
}

std::vector<Point2D> GridState::collectBluePoints() const
{
    std::vector<Point2D> points;
    for (int row = 0; row < _gridSize; ++row) {
        for (int col = 0; col < _gridSize; ++col) {
            if (_cells[static_cast<std::size_t>(index(col, row))] == GridPointState::Blue) {
                points.push_back(Point2D(static_cast<double>(col), static_cast<double>(row)));
            }
        }
    }
    return points;
}

int GridState::countBluePoints() const
{
    int count = 0;
    for (std::size_t i = 0; i < _cells.size(); ++i) {
        if (_cells[i] == GridPointState::Blue) {
            ++count;
        }
    }
    return count;
}

} // namespace articulus
