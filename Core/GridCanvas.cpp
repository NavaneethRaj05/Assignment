#include "GridCanvas.h"

namespace articulus {

GridCanvas::GridCanvas(int gridSize)
    : _grid(gridSize)
    , _viewport(gridSize)
{
}

GridCanvas::~GridCanvas()
{
}

void GridCanvas::onResize(GLuint width, GLuint height)
{
    _viewport.updateCanvasSize(width, height);
}

void GridCanvas::display()
{
    clear();
    renderGridPoints();
    renderOverlay();
    swapBuffers();
}

void GridCanvas::renderGridPoints()
{
    const int n = _grid.size();
    const ColorRgb gray = Palette::grayPoint();
    const ColorRgb blue = Palette::bluePoint();

    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            const Point2D px = _viewport.gridCellToCanvas(col, row);
            const ColorRgb c = (_grid.get(col, row) == GridPointState::Blue) ? blue : gray;
            drawPointF(px.x, px.y, c.r, c.g, c.b);
        }
    }
}

void GridCanvas::drawGridCircle(const Point2D& logicalCenter,
                                double logicalRadius,
                                const ColorRgb& color,
                                GLfloat lineWidth)
{
    const Point2D pxCenter = _viewport.gridToCanvas(logicalCenter);
    const double pxRadius = _viewport.gridLengthToCanvas(logicalRadius);
    drawCircleF(pxCenter.x, pxCenter.y, pxRadius, color.r, color.g, color.b, lineWidth);
}

void GridCanvas::drawGridEllipse(const Point2D& logicalCenter,
                                 double semiMajor,
                                 double semiMinor,
                                 double angleRad,
                                 const ColorRgb& color,
                                 GLfloat lineWidth)
{
    const Point2D pxCenter = _viewport.gridToCanvas(logicalCenter);
    const double pxMajor = _viewport.gridLengthToCanvas(semiMajor);
    const double pxMinor = _viewport.gridLengthToCanvas(semiMinor);
    drawEllipseF(pxCenter.x, pxCenter.y, pxMajor, pxMinor, angleRad,
                 color.r, color.g, color.b, lineWidth);
}

} // namespace articulus
