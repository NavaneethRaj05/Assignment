#ifndef PROBLEM2_CIRCLE_FIT_CANVAS_H
#define PROBLEM2_CIRCLE_FIT_CANVAS_H

#include "CircleFitter.h"
#include "GridCanvas.h"

namespace articulus {

//! Interactive canvas for Problem 2: click grid points to toggle them blue/gray,
//! press 'G' to compute and display the geometric best-fit circle, and 'C' to clear.
class CircleFitCanvas : public GridCanvas
{
public:
    CircleFitCanvas();
    virtual ~CircleFitCanvas();

    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

protected:
    void renderOverlay() override;

private:
    void resetAll();
    void fitSelectedPoints();

    bool _hasFit;
    CircleFitResult _fitResult;
};

} // namespace articulus

#endif // PROBLEM2_CIRCLE_FIT_CANVAS_H
