#ifndef CORE_GRID_CANVAS_H
#define CORE_GRID_CANVAS_H

#include "Canvas.h"
#include "GridState.h"
#include "GridViewport.h"

namespace articulus {

//! Intermediate base class shared by all grid-based problems.
//! Owns the logical GridState and GridViewport mapping, and provides helpers
//! for rendering the 20x20 lattice and geometric primitives specified in grid space.
class GridCanvas : public Canvas
{
public:
    explicit GridCanvas(int gridSize = GridViewport::kDefaultGridSize);
    virtual ~GridCanvas();

    void onResize(GLuint width, GLuint height) override;
    void display() override;

protected:
    //! Subclasses override this to render circles/ellipses over the grid.
    virtual void renderOverlay() = 0;

    void renderGridPoints();
    void drawGridCircle(const Point2D& logicalCenter,
                        double logicalRadius,
                        const ColorRgb& color,
                        GLfloat lineWidth);
    void drawGridEllipse(const Point2D& logicalCenter,
                         double semiMajor,
                         double semiMinor,
                         double angleRad,
                         const ColorRgb& color,
                         GLfloat lineWidth);

    GridState _grid;
    GridViewport _viewport;
};

} // namespace articulus

#endif // CORE_GRID_CANVAS_H
