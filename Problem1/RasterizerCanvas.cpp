#include "RasterizerCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace articulus {

namespace {

const GLfloat kPreviewLineWidth = 1.6f;
const GLfloat kThickBlueWidth = 3.0f;
const GLfloat kThinRedWidth = 1.2f;

} // namespace

RasterizerCanvas::RasterizerCanvas()
    : GridCanvas(GridViewport::kDefaultGridSize)
    , _isDragging(false)
    , _hasResult(false)
    , _circleCenter(0.0, 0.0)
    , _circleRadius(0.0)
{
}

RasterizerCanvas::~RasterizerCanvas()
{
}

void RasterizerCanvas::resetAll()
{
    _grid.reset();
    _isDragging = false;
    _hasResult = false;
    _circleRadius = 0.0;
    _rasterResult = RasterizedCircle();
}

void RasterizerCanvas::renderOverlay()
{
    if (_isDragging) {
        if (_circleRadius > 0.0) {
            drawGridCircle(_circleCenter, _circleRadius, Palette::previewBlue(), kPreviewLineWidth);
        }
        return;
    }

    if (_hasResult) {
        if (_rasterResult.hasBoundingCircles) {
            drawGridCircle(_circleCenter, _rasterResult.innerRadius, Palette::thinRed(), kThinRedWidth);
            drawGridCircle(_circleCenter, _rasterResult.outerRadius, Palette::thinRed(), kThinRedWidth);
        }
        drawGridCircle(_circleCenter, _circleRadius, Palette::thickBlue(), kThickBlueWidth);
    }
}

void RasterizerCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        resetAll();
        _circleCenter = _viewport.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _circleRadius = 0.0;
        _isDragging = true;
    } else if (state == GLUT_UP && _isDragging) {
        const Point2D boundaryPt = _viewport.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _circleRadius = _circleCenter.distanceTo(boundaryPt);
        _isDragging = false;

        _rasterResult = CircleRasterizer::rasterize(_circleCenter, _circleRadius, _grid.size());
        for (std::size_t i = 0; i < _rasterResult.points.size(); ++i) {
            const GridCoord& pt = _rasterResult.points[i];
            _grid.set(pt.col, pt.row, GridPointState::Blue);
        }
        _hasResult = true;

        std::cout << std::fixed << std::setprecision(3)
                  << "Circle center=(" << _circleCenter.x << ", " << _circleCenter.y << "), "
                  << "R=" << _circleRadius
                  << " -> highlighted " << _rasterResult.points.size() << " points";
        if (_rasterResult.hasBoundingCircles) {
            std::cout << ", R_inner=" << _rasterResult.innerRadius
                      << ", R_outer=" << _rasterResult.outerRadius;
        }
        std::cout << std::endl;
    }

    refresh();
}

void RasterizerCanvas::onMouseDrag(int x, int y)
{
    if (!_isDragging) {
        return;
    }
    const Point2D current = _viewport.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
    _circleRadius = _circleCenter.distanceTo(current);
    refresh();
}

void RasterizerCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 'c':
    case 'C':
        resetAll();
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}

} // namespace articulus
