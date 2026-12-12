#include "CircleFitter.h"
#include "LinearAlgebra.h"
#include <algorithm>
#include <cmath>

namespace articulus {

namespace {

double computeCircleSse(const std::vector<Point2D>& points, const Point2D& center, double radius)
{
    double sse = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double d = points[i].distanceTo(center);
        const double r = d - radius;
        sse += r * r;
    }
    return sse;
}

bool computeTaubinInitialCircle(const std::vector<Point2D>& points,
                                Point2D& outCenter,
                                double& outRadius)
{
    const double n = static_cast<double>(points.size());
    Point2D mean(0.0, 0.0);
    for (std::size_t i = 0; i < points.size(); ++i) {
        mean = mean + points[i];
    }
    mean = mean / n;

    double mxx = 0.0;
    double myy = 0.0;
    double mxy = 0.0;
    double mxz = 0.0;
    double myz = 0.0;
    double mzz = 0.0;

    for (std::size_t i = 0; i < points.size(); ++i) {
        const double xi = points[i].x - mean.x;
        const double yi = points[i].y - mean.y;
        const double zi = xi * xi + yi * yi;

        mxx += xi * xi;
        myy += yi * yi;
        mxy += xi * yi;
        mxz += xi * zi;
        myz += yi * zi;
        mzz += zi * zi;
    }

    mxx /= n;
    myy /= n;
    mxy /= n;
    mxz /= n;
    myz /= n;
    mzz /= n;

    const double mz = mxx + myy;
    const double covXy = mxx * myy - mxy * mxy;
    const double trace = mxx + myy;
    const double disc = std::sqrt(std::max(0.0, (mxx - myy) * (mxx - myy) + 4.0 * mxy * mxy));
    const double eigMin = 0.5 * (trace - disc);
    const double eigMax = 0.5 * (trace + disc);

    if (eigMax <= 1e-12 || eigMin <= 1e-10 * eigMax) {
        return false;
    }

    const double varZ = mzz - mz * mz;
    const double c2 = 4.0 * covXy + 3.0 * mz * mz - mzz;
    const double c1 = varZ * mz + 4.0 * covXy * mz - mxz * mxz - myz * myz;
    const double c0 = mxz * (mxz * myy - myz * mxy) + myz * (myz * mxx - mxz * mxy) - varZ * covXy;
    const double c22 = c2 + c2;
    const double c33 = 3.0 * c22; // Not used directly; derivative uses 3*c3*x^2 + 2*c2*x + c1, with c3 = 4*mz.
    (void)c33;

    // Taubin's characteristic polynomial: P(eta) = 4*mz*eta^3 + c2*eta^2 + c1*eta + c0 = 0
    // Start Newton iteration from eta = 0, which converges reliably to the smallest positive root.
    double eta = 0.0;
    double pEta = c0;
    for (int iter = 0; iter < 32; ++iter) {
        const double dP = c1 + eta * (c22 + 12.0 * mz * eta);
        if (std::abs(dP) < 1e-18) {
            break;
        }
        const double nextEta = eta - pEta / dP;
        const double nextP = c0 + nextEta * (c1 + nextEta * (c2 + 4.0 * mz * nextEta));
        if (std::abs(nextEta - eta) <= 1e-14 * (1.0 + std::abs(eta))) {
            eta = nextEta;
            break;
        }
        eta = nextEta;
        pEta = nextP;
    }

    const double det = eta * eta - eta * mz + covXy;
    if (std::abs(det) <= 1e-14 * (eigMax * eigMax + 1.0)) {
        // Fallback to Kasa 2x2 centered solve if Taubin's determinant nearly vanishes.
        const double kasaDet = mxx * myy - mxy * mxy;
        if (std::abs(kasaDet) <= 1e-14 * eigMax * eigMax) {
            return false;
        }
        const double cu = 0.5 * (mxz * myy - myz * mxy) / kasaDet;
        const double cv = 0.5 * (mxx * myz - mxy * mxz) / kasaDet;
        outCenter = Point2D(mean.x + cu, mean.y + cv);
        outRadius = std::sqrt(std::max(0.0, cu * cu + cv * cv + mz));
        return outRadius > 0.0;
    }

    const double cu = 0.5 * (mxz * (myy - eta) - myz * mxy) / det;
    const double cv = 0.5 * (myz * (mxx - eta) - mxz * mxy) / det;
    outCenter = Point2D(mean.x + cu, mean.y + cv);
    outRadius = std::sqrt(std::max(0.0, cu * cu + cv * cv + mz - 2.0 * eta));
    return outRadius > 0.0;
}

} // namespace

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points)
{
    CircleFitResult result;
    const std::size_t n = points.size();

    if (n < 2) {
        result.status = FitStatus::InsufficientPoints;
        return result;
    }

    if (n == 2) {
        const double dist = points[0].distanceTo(points[1]);
        if (dist <= 1e-12) {
            result.status = FitStatus::InsufficientPoints;
            return result;
        }
        result.center = (points[0] + points[1]) * 0.5;
        result.radius = 0.5 * dist;
        result.rmsError = 0.0;
        result.iterations = 0;
        result.status = FitStatus::Ok;
        return result;
    }

    Point2D center;
    double radius = 0.0;
    if (!computeTaubinInitialCircle(points, center, radius)) {
        result.status = FitStatus::CollinearPoints;
        return result;
    }

    double currentSse = computeCircleSse(points, center, radius);
    double lambda = 1e-3;
    const int maxIterations = 50;
    int usedIterations = 0;

    for (int iter = 0; iter < maxIterations; ++iter) {
        usedIterations = iter + 1;
        std::vector<std::vector<double>> JtJ(3, std::vector<double>(3, 0.0));
        std::vector<double> Jtr(3, 0.0);

        for (std::size_t i = 0; i < n; ++i) {
            const double dx = points[i].x - center.x;
            const double dy = points[i].y - center.y;
            const double dist = std::sqrt(dx * dx + dy * dy);
            const double residual = dist - radius;

            double j0 = 0.0;
            double j1 = 0.0;
            const double j2 = -1.0;
            if (dist > 1e-12) {
                j0 = -dx / dist;
                j1 = -dy / dist;
            }

            const double j[3] = { j0, j1, j2 };
            for (int r = 0; r < 3; ++r) {
                Jtr[r] += j[r] * residual;
                for (int c = 0; c < 3; ++c) {
                    JtJ[r][c] += j[r] * j[c];
                }
            }
        }

        std::vector<double> delta;
        if (!linalg::solveDampedNormalEquations(JtJ, Jtr, lambda, delta)) {
            lambda = std::min(lambda * 10.0, 1e10);
            continue;
        }

        const Point2D candidateCenter(center.x + delta[0], center.y + delta[1]);
        const double candidateRadius = radius + delta[2];
        if (candidateRadius <= 1e-9) {
            lambda = std::min(lambda * 10.0, 1e10);
            continue;
        }

        const double candidateSse = computeCircleSse(points, candidateCenter, candidateRadius);
        if (candidateSse <= currentSse) {
            const double stepNorm = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
            const double improvement = currentSse - candidateSse;

            center = candidateCenter;
            radius = candidateRadius;
            currentSse = candidateSse;
            lambda = std::max(lambda * 0.3, 1e-12);

            if (stepNorm < 1e-10 || improvement <= 1e-12 * (1.0 + currentSse)) {
                break;
            }
        } else {
            lambda = std::min(lambda * 10.0, 1e10);
            if (lambda >= 1e10) {
                break;
            }
        }
    }

    result.status = FitStatus::Ok;
    result.center = center;
    result.radius = radius;
    result.rmsError = std::sqrt(currentSse / static_cast<double>(n));
    result.iterations = usedIterations;
    return result;
}

std::string CircleFitter::statusMessage(FitStatus status)
{
    switch (status) {
    case FitStatus::Ok:
        return "Best-fit circle computed successfully.";
    case FitStatus::InsufficientPoints:
        return "Select at least 2 distinct points (3+ non-collinear recommended) to fit a circle.";
    case FitStatus::CollinearPoints:
        return "Selected points are collinear; no finite circle exists.";
    case FitStatus::NumericalFailure:
        return "Unable to converge to a stable circle fit for these points.";
    default:
        return "Unknown status.";
    }
}

} // namespace articulus
