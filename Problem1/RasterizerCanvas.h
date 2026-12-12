#ifndef PROBLEM1_RASTERIZER_CANVAS_H
#define PROBLEM1_RASTERIZER_CANVAS_H

#include "CircleRasterizer.h"
#include "GridCanvas.h"

namespace articulus {

//! Interactive canvas for Problem 1: click-and-drag continuous circle definition
//! and radial nearest-neighbor rasterization onto a 20x20 grid.
class RasterizerCanvas : public GridCanvas
{
public:
    RasterizerCanvas();
    virtual ~RasterizerCanvas();

    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseDrag(int x, int y) override;

protected:
    void renderOverlay() override;

private:
    void resetAll();

    bool _isDragging;
    bool _hasResult;
    Point2D _circleCenter;
    double _circleRadius;
    RasterizedCircle _rasterResult;
};

} // namespace articulus

#endif // PROBLEM1_RASTERIZER_CANVAS_H
