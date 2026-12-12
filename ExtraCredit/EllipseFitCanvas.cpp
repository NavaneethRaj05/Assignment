#include "EllipseFitCanvas.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

namespace articulus {

namespace {

const double kRadToDeg = 57.2957795130823208768;
const GLfloat kFitEllipseLineWidth = 2.5f;

} // namespace

EllipseFitCanvas::EllipseFitCanvas()
    : GridCanvas(GridViewport::kDefaultGridSize)
    , _hasFit(false)
{
}

EllipseFitCanvas::~EllipseFitCanvas()
{
}

void EllipseFitCanvas::resetAll()
{
    _grid.reset();
    _hasFit = false;
    _fitResult = EllipseFitResult();
}

void EllipseFitCanvas::fitSelectedPoints()
{
    const std::vector<Point2D> selected = _grid.collectBluePoints();
    _fitResult = EllipseFitter::fit(selected);

    if (_fitResult.succeeded()) {
        _hasFit = true;
        std::cout << std::fixed << std::setprecision(4)
                  << "Best-fit ellipse (" << selected.size() << " points): "
                  << "center=(" << _fitResult.center.x << ", " << _fitResult.center.y << "), "
                  << "a=" << _fitResult.semiMajor << ", b=" << _fitResult.semiMinor
                  << ", angle=" << (_fitResult.angleRad * kRadToDeg) << " deg"
                  << ", RMS=" << _fitResult.rmsError
                  << ", iters=" << _fitResult.iterations << std::endl;
    } else {
        _hasFit = false;
        if (_fitResult.status == FitStatus::InsufficientPoints) {
            std::cout << "Select at least 2 distinct points (5+ non-collinear recommended for a general ellipse)."
                      << std::endl;
        } else {
            std::cout << CircleFitter::statusMessage(_fitResult.status) << std::endl;
        }
    }
}

void EllipseFitCanvas::renderOverlay()
{
    if (_hasFit && _fitResult.succeeded()) {
        drawGridEllipse(_fitResult.center,
                        _fitResult.semiMajor,
                        _fitResult.semiMinor,
                        _fitResult.angleRad,
                        Palette::thickBlue(),
                        kFitEllipseLineWidth);
    }
}

void EllipseFitCanvas::onMouseButton(int button, int state, int x, int y)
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

void EllipseFitCanvas::onKeyboard(unsigned char key, int x, int y)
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
