#ifndef CORE_CIRCLE_FITTER_H
#define CORE_CIRCLE_FITTER_H

#include "Point2D.h"
#include <string>
#include <vector>

namespace articulus {

enum class FitStatus
{
    Ok = 0,
    InsufficientPoints,
    CollinearPoints,
    NumericalFailure
};

struct CircleFitResult
{
    FitStatus status;
    Point2D center;
    double radius;
    double rmsError;
    int iterations;

    CircleFitResult()
        : status(FitStatus::InsufficientPoints)
        , center(0.0, 0.0)
        , radius(0.0)
        , rmsError(0.0)
        , iterations(0)
    {
    }

    bool succeeded() const { return status == FitStatus::Ok; }
};

//! Fits the geometric least-squares best circle to a set of 2D points.
//! Stage 1 computes a bias-reduced Taubin algebraic estimate in centroid-centered coordinates.
//! Stage 2 refines (cx, cy, R) via Levenberg-Marquardt on true Euclidean orthogonal residuals.
class CircleFitter
{
public:
    static CircleFitResult fit(const std::vector<Point2D>& points);
    static std::string statusMessage(FitStatus status);
};

} // namespace articulus

#endif // CORE_CIRCLE_FITTER_H
