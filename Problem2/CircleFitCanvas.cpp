#include "CircleFitCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

namespace articulus {

namespace {

const GLfloat kFitCircleLineWidth = 2.5f;

} // namespace

CircleFitCanvas::CircleFitCanvas()
    : GridCanvas(GridViewport::kDefaultGridSize)
    , _hasFit(false)
{
}

CircleFitCanvas::~CircleFitCanvas()
{
}

void CircleFitCanvas::resetAll()
{
    _grid.reset();
    _hasFit = false;
    _fitResult = CircleFitResult();
}

void CircleFitCanvas::fitSelectedPoints()
{
    const std::vector<Point2D> selected = _grid.collectBluePoints();
    _fitResult = CircleFitter::fit(selected);

    if (_fitResult.succeeded()) {
        _hasFit = true;
        std::cout << std::fixed << std::setprecision(4)
                  << "Best-fit circle (" << selected.size() << " points): "
                  << "center=(" << _fitResult.center.x << ", " << _fitResult.center.y << "), "
                  << "R=" << _fitResult.radius
                  << ", RMS=" << _fitResult.rmsError
                  << ", iters=" << _fitResult.iterations << std::endl;
    } else {
        _hasFit = false;
        std::cout << CircleFitter::statusMessage(_fitResult.status) << std::endl;
    }
}

void CircleFitCanvas::renderOverlay()
{
    if (_hasFit && _fitResult.succeeded()) {
        drawGridCircle(_fitResult.center, _fitResult.radius, Palette::thickBlue(), kFitCircleLineWidth);
    }
}

void CircleFitCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    GridCoord hit;
    if (_viewport.hitTestGridPoint(static_cast<double>(x), static_cast<double>(y), hit)) {
        _grid.toggle(hit.col, hit.row);
        _hasFit = false;
        refresh();
    }
}

void CircleFitCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 'g':
    case 'G':
        fitSelectedPoints();
        refresh();
        break;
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
