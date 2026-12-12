#ifndef EXTRA_CREDIT_ELLIPSE_FIT_CANVAS_H
#define EXTRA_CREDIT_ELLIPSE_FIT_CANVAS_H

#include "EllipseFitter.h"
#include "GridCanvas.h"

namespace articulus {

//! Interactive canvas for Extra Credit: click grid points to toggle them blue/gray,
//! press 'G' to generate the geometric best-fit ellipse, and 'C' to clear.
class EllipseFitCanvas : public GridCanvas
{
public:
    EllipseFitCanvas();
    virtual ~EllipseFitCanvas();

    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

protected:
    void renderOverlay() override;

private:
    void resetAll();
    void fitSelectedPoints();

    bool _hasFit;
    EllipseFitResult _fitResult;
};

} // namespace articulus

#endif // EXTRA_CREDIT_ELLIPSE_FIT_CANVAS_H
