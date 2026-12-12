#ifndef CORE_ELLIPSE_FITTER_H
#define CORE_ELLIPSE_FITTER_H

#include "CircleFitter.h"
#include "Point2D.h"
#include <vector>

namespace articulus {

struct EllipseFitResult
{
    FitStatus status;
    Point2D center;
    double semiMajor;
    double semiMinor;
    double angleRad;
    double rmsError;
    int iterations;

    EllipseFitResult()
        : status(FitStatus::InsufficientPoints)
        , center(0.0, 0.0)
        , semiMajor(0.0)
        , semiMinor(0.0)
        , angleRad(0.0)
        , rmsError(0.0)
        , iterations(0)
    {
    }

    bool succeeded() const { return status == FitStatus::Ok; }
};

//! Fits the geometric least-squares best ellipse to a set of 2D points.
//! Stage 1 computes the Halir-Flusser (1998) direct constrained algebraic ellipse fit
//! in centroid-normalized coordinates using a 3x3 block-reduced eigensystem.
//! Stage 2 refines (cx, cy, a, b, theta) via Levenberg-Marquardt minimizing exact
//! orthogonal Euclidean distances using analytical Envelope-Theorem gradients.
class EllipseFitter
{
public:
    static EllipseFitResult fit(const std::vector<Point2D>& points);

    //! Signed Euclidean distance from point p to the ellipse (negative inside, positive outside).
    //! Optionally returns the outward unit normal and local parameter t* in [0, pi/2].
    static double signedOrthogonalDistance(const Point2D& p,
                                           const Point2D& center,
                                           double semiMajor,
                                           double semiMinor,
                                           double angleRad);
};

} // namespace articulus

#endif // CORE_ELLIPSE_FITTER_H
