#include "EllipseFitter.h"
#include "LinearAlgebra.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace articulus {

namespace {

const double kPi = 3.14159265358979323846;
const double kHalfPi = 1.57079632679489661923;

void canonicalizeEllipse(double& semiMajor, double& semiMinor, double& angleRad)
{
    if (semiMinor > semiMajor) {
        std::swap(semiMajor, semiMinor);
        angleRad += kHalfPi;
    }
    while (angleRad >= kHalfPi) {
        angleRad -= kPi;
    }
    while (angleRad < -kHalfPi) {
        angleRad += kPi;
    }
}

//! Solve for the closest point (eu, ev) on the first-quadrant ellipse (a cos t, b sin t),
//! t in [0, pi/2], to query point (u >= 0, v >= 0).
void closestPointFirstQuadrant(double u,
                                 double v,
                                 double a,
                                 double b,
                                 double& outEu,
                                 double& outEv,
                                 double& outT)
{
    if (u <= 0.0 && v <= 0.0) {
        if (a >= b) {
            outEu = 0.0;
            outEv = b;
            outT = kHalfPi;
        } else {
            outEu = a;
            outEv = 0.0;
            outT = 0.0;
        }
        return;
    }

    if (v <= 0.0) {
        const double evoluteX = (a * a - b * b) / a;
        if (a <= b || u >= evoluteX) {
            outEu = a;
            outEv = 0.0;
            outT = 0.0;
            return;
        }
        const double cosT = std::max(-1.0, std::min(1.0, (a * u) / (a * a - b * b)));
        outT = std::acos(cosT);
        outEu = a * std::cos(outT);
        outEv = b * std::sin(outT);
        return;
    }

    if (u <= 0.0) {
        const double evoluteY = (b * b - a * a) / b;
        if (b <= a || v >= evoluteY) {
            outEu = 0.0;
            outEv = b;
            outT = kHalfPi;
            return;
        }
        const double sinT = std::max(-1.0, std::min(1.0, (b * v) / (b * b - a * a)));
        outT = std::asin(sinT);
        outEu = a * std::cos(outT);
        outEv = b * std::sin(outT);
        return;
    }

    double lo = 0.0;
    double hi = kHalfPi;
    double t = std::atan2(a * v, b * u);
    const double c2 = a * a - b * b;
    const double scaleTol = 1e-13 * (a * a + b * b + a * u + b * v + 1.0);

    for (int iter = 0; iter < 30; ++iter) {
        const double ct = std::cos(t);
        const double st = std::sin(t);
        const double g = c2 * ct * st - a * u * st + b * v * ct;
        if (std::abs(g) <= scaleTol) {
            break;
        }
        if (g > 0.0) {
            lo = std::max(lo, t);
        } else {
            hi = std::min(hi, t);
        }

        const double dg = c2 * (ct * ct - st * st) - a * u * ct - b * v * st;
        if (std::abs(dg) > 1e-14) {
            const double nextT = t - g / dg;
            if (nextT > lo && nextT < hi) {
                t = nextT;
                continue;
            }
        }
        t = 0.5 * (lo + hi);
    }

    outT = t;
    outEu = a * std::cos(t);
    outEv = b * std::sin(t);
}

double signedDistanceAndGradient(const Point2D& p,
                                 const Point2D& center,
                                 double a,
                                 double b,
                                 double theta,
                                 double outGrad[5])
{
    const double ct = std::cos(theta);
    const double st = std::sin(theta);
    const double dx = p.x - center.x;
    const double dy = p.y - center.y;

    const double u = dx * ct + dy * st;
    const double v = -dx * st + dy * ct;

    const double su = (u >= 0.0) ? 1.0 : -1.0;
    const double sv = (v >= 0.0) ? 1.0 : -1.0;

    double euQ = 0.0;
    double evQ = 0.0;
    double t = 0.0;
    closestPointFirstQuadrant(std::abs(u), std::abs(v), a, b, euQ, evQ, t);

    const double eu = su * euQ;
    const double ev = sv * evQ;

    const double gx = eu / (a * a);
    const double gy = ev / (b * b);
    const double gNorm = std::sqrt(gx * gx + gy * gy);
    const double nu = (gNorm > 1e-15) ? (gx / gNorm) : su;
    const double nv = (gNorm > 1e-15) ? (gy / gNorm) : 0.0;

    const double nx = nu * ct - nv * st;
    const double ny = nu * st + nv * ct;

    const double distMag = std::sqrt((u - eu) * (u - eu) + (v - ev) * (v - ev));
    const double insideOutside = (u * u) / (a * a) + (v * v) / (b * b) - 1.0;
    const double signedDist = (insideOutside < 0.0) ? -distMag : distMag;

    // Envelope Theorem gradient of minimum distance with respect to (cx, cy, a, b, theta).
    outGrad[0] = -nx;
    outGrad[1] = -ny;
    outGrad[2] = -nu * su * std::cos(t);
    outGrad[3] = -nv * sv * std::sin(t);
    outGrad[4] = nu * ev - nv * eu;

    return signedDist;
}

double computeEllipseSse(const std::vector<Point2D>& points,
                         const Point2D& center,
                         double a,
                         double b,
                         double theta)
{
    double sse = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double d = EllipseFitter::signedOrthogonalDistance(points[i], center, a, b, theta);
        sse += d * d;
    }
    return sse;
}

bool computeHalirFlusserInitialEllipse(const std::vector<Point2D>& points,
                                       Point2D& outCenter,
                                       double& outA,
                                       double& outB,
                                       double& outTheta)
{
    const double n = static_cast<double>(points.size());
    Point2D mean(0.0, 0.0);
    for (std::size_t i = 0; i < points.size(); ++i) {
        mean = mean + points[i];
    }
    mean = mean / n;

    double cxx = 0.0;
    double cyy = 0.0;
    double cxy = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double dx = points[i].x - mean.x;
        const double dy = points[i].y - mean.y;
        cxx += dx * dx;
        cyy += dy * dy;
        cxy += dx * dy;
    }
    cxx /= n;
    cyy /= n;
    cxy /= n;

    const double traceCov = cxx + cyy;
    const double discCov = std::sqrt(std::max(0.0, (cxx - cyy) * (cxx - cyy) + 4.0 * cxy * cxy));
    const double eigMin = 0.5 * (traceCov - discCov);
    const double eigMax = 0.5 * (traceCov + discCov);
    if (eigMax <= 1e-12 || eigMin <= 1e-10 * eigMax) {
        return false;
    }

    const double scale = std::sqrt(traceCov);

    double S1[3][3] = { {0,0,0}, {0,0,0}, {0,0,0} };
    double S2[3][3] = { {0,0,0}, {0,0,0}, {0,0,0} };
    double S3[3][3] = { {0,0,0}, {0,0,0}, {0,0,0} };

    for (std::size_t k = 0; k < points.size(); ++k) {
        const double x = (points[k].x - mean.x) / scale;
        const double y = (points[k].y - mean.y) / scale;
        const double d1[3] = { x * x, x * y, y * y };
        const double d2[3] = { x, y, 1.0 };

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                S1[i][j] += d1[i] * d1[j];
                S2[i][j] += d1[i] * d2[j];
                S3[i][j] += d2[i] * d2[j];
            }
        }
    }

    double invS3[3][3];
    if (!linalg::invert3x3(S3, invS3)) {
        return false;
    }

    // T = -S3^-1 * S2^T
    double T[3][3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += invS3[i][k] * S2[j][k];
            }
            T[i][j] = -sum;
        }
    }

    // Sred = S1 + S2 * T
    double S2T[3][3];
    linalg::multiply3x3(S2, T, S2T);
    double Sred[3][3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            Sred[i][j] = S1[i][j] + S2T[i][j];
        }
    }

    // M = C1^-1 * Sred
    const double C1Inv[3][3] = {
        { 0.0,  0.0, 0.5 },
        { 0.0, -1.0, 0.0 },
        { 0.5,  0.0, 0.0 }
    };
    double M[3][3];
    linalg::multiply3x3(C1Inv, Sred, M);

    const double t1 = M[0][0] + M[1][1] + M[2][2];
    const double t2 = (M[0][0] * M[1][1] - M[0][1] * M[1][0])
                    + (M[0][0] * M[2][2] - M[0][2] * M[2][0])
                    + (M[1][1] * M[2][2] - M[1][2] * M[2][1]);
    const double t3 = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1])
                    - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
                    + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

    double roots[3];
    const int numRoots = linalg::solveDepressedCubicRealRoots(t1, t2, t3, roots);

    bool found = false;
    double bestRatio = std::numeric_limits<double>::max();
    double bestA1[3] = { 0.0, 0.0, 0.0 };

    for (int r = 0; r < numRoots; ++r) {
        double shifted[3][3];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                shifted[i][j] = M[i][j] - ((i == j) ? roots[r] : 0.0);
            }
        }
        double v[3];
        linalg::smallestRightSingularVector3x3(shifted, v);
        const double ellipseCond = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (ellipseCond > 1e-10) {
            double vSredV = 0.0;
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    vSredV += v[i] * Sred[i][j] * v[j];
                }
            }
            const double ratio = vSredV / ellipseCond;
            if (!found || ratio < bestRatio) {
                found = true;
                bestRatio = ratio;
                bestA1[0] = v[0];
                bestA1[1] = v[1];
                bestA1[2] = v[2];
            }
        }
    }

    if (!found) {
        return false;
    }

    double a2[3] = { 0.0, 0.0, 0.0 };
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            a2[i] += T[i][j] * bestA1[j];
        }
    }

    double A = bestA1[0];
    double B = bestA1[1];
    double C = bestA1[2];
    double D = a2[0];
    double E = a2[1];
    double F = a2[2];

    if (A < 0.0) {
        A = -A; B = -B; C = -C; D = -D; E = -E; F = -F;
    }

    const double det2 = 4.0 * A * C - B * B;
    if (det2 <= 1e-12) {
        return false;
    }

    const double cxNorm = (B * E - 2.0 * C * D) / det2;
    const double cyNorm = (B * D - 2.0 * A * E) / det2;
    const double fc = A * cxNorm * cxNorm + B * cxNorm * cyNorm + C * cyNorm * cyNorm
                    + D * cxNorm + E * cyNorm + F;
    if (fc >= -1e-12) {
        return false;
    }

    const double q00 = A / (-fc);
    const double q01 = (0.5 * B) / (-fc);
    const double q11 = C / (-fc);
    const double qTrace = q00 + q11;
    const double qDisc = std::sqrt(std::max(0.0, (q00 - q11) * (q00 - q11) + 4.0 * q01 * q01));
    const double lamMin = 0.5 * (qTrace - qDisc);
    const double lamMax = 0.5 * (qTrace + qDisc);
    if (lamMin <= 1e-12 || lamMax <= 1e-12) {
        return false;
    }

    outCenter = Point2D(mean.x + cxNorm * scale, mean.y + cyNorm * scale);
    outA = scale / std::sqrt(lamMin);
    outB = scale / std::sqrt(lamMax);
    outTheta = 0.5 * std::atan2(-B, -(A - C));
    canonicalizeEllipse(outA, outB, outTheta);
    return (outA > 1e-6 && outB > 1e-6 && (outA / outB) <= 50.0);
}

} // namespace

double EllipseFitter::signedOrthogonalDistance(const Point2D& p,
                                               const Point2D& center,
                                               double semiMajor,
                                               double semiMinor,
                                               double angleRad)
{
    const double ct = std::cos(angleRad);
    const double st = std::sin(angleRad);
    const double dx = p.x - center.x;
    const double dy = p.y - center.y;

    const double u = dx * ct + dy * st;
    const double v = -dx * st + dy * ct;

    double euQ = 0.0;
    double evQ = 0.0;
    double t = 0.0;
    closestPointFirstQuadrant(std::abs(u), std::abs(v), semiMajor, semiMinor, euQ, evQ, t);

    const double eu = (u >= 0.0) ? euQ : -euQ;
    const double ev = (v >= 0.0) ? evQ : -evQ;
    const double distMag = std::sqrt((u - eu) * (u - eu) + (v - ev) * (v - ev));
    const double insideOutside = (u * u) / (semiMajor * semiMajor)
                               + (v * v) / (semiMinor * semiMinor) - 1.0;
    return (insideOutside < 0.0) ? -distMag : distMag;
}

EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& points)
{
    EllipseFitResult result;
    const std::size_t n = points.size();

    if (n < 2) {
        result.status = FitStatus::InsufficientPoints;
        return result;
    }

    // With 2..4 points, a general 5-DOF ellipse is underdetermined;
    // return the minimum-eccentricity ellipse (the best-fit circle).
    if (n < 5) {
        const CircleFitResult circleFit = CircleFitter::fit(points);
        result.status = circleFit.status;
        if (circleFit.succeeded()) {
            result.center = circleFit.center;
            result.semiMajor = circleFit.radius;
            result.semiMinor = circleFit.radius;
            result.angleRad = 0.0;
            result.rmsError = circleFit.rmsError;
            result.iterations = circleFit.iterations;
        }
        return result;
    }

    Point2D center;
    double semiMajor = 0.0;
    double semiMinor = 0.0;
    double angleRad = 0.0;

    if (!computeHalirFlusserInitialEllipse(points, center, semiMajor, semiMinor, angleRad)) {
        const CircleFitResult fallbackCircle = CircleFitter::fit(points);
        if (!fallbackCircle.succeeded()) {
            result.status = fallbackCircle.status;
            return result;
        }
        center = fallbackCircle.center;
        semiMajor = fallbackCircle.radius;
        semiMinor = fallbackCircle.radius;
        angleRad = 0.0;
    }

    double currentSse = computeEllipseSse(points, center, semiMajor, semiMinor, angleRad);
    double lambda = 1e-2;
    const int maxIterations = 60;
    int usedIterations = 0;

    for (int iter = 0; iter < maxIterations; ++iter) {
        usedIterations = iter + 1;
        std::vector<std::vector<double>> JtJ(5, std::vector<double>(5, 0.0));
        std::vector<double> Jtr(5, 0.0);

        for (std::size_t i = 0; i < n; ++i) {
            double grad[5];
            const double r = signedDistanceAndGradient(
                points[i], center, semiMajor, semiMinor, angleRad, grad);

            for (int row = 0; row < 5; ++row) {
                Jtr[row] += grad[row] * r;
                for (int col = 0; col < 5; ++col) {
                    JtJ[row][col] += grad[row] * grad[col];
                }
            }
        }

        std::vector<double> delta;
        if (!linalg::solveDampedNormalEquations(JtJ, Jtr, lambda, delta)) {
            lambda = std::min(lambda * 10.0, 1e10);
            continue;
        }

        const Point2D candCenter(center.x + delta[0], center.y + delta[1]);
        double candA = semiMajor + delta[2];
        double candB = semiMinor + delta[3];
        double candTheta = angleRad + delta[4];

        if (candA <= 1e-4 || candB <= 1e-4 || candA > 200.0 || candB > 200.0) {
            lambda = std::min(lambda * 10.0, 1e10);
            continue;
        }
        canonicalizeEllipse(candA, candB, candTheta);
        if ((candA / candB) > 50.0) {
            lambda = std::min(lambda * 10.0, 1e10);
            continue;
        }

        const double candSse = computeEllipseSse(points, candCenter, candA, candB, candTheta);
        if (candSse <= currentSse) {
            double stepSq = 0.0;
            for (int k = 0; k < 5; ++k) {
                stepSq += delta[k] * delta[k];
            }
            const double improvement = currentSse - candSse;

            center = candCenter;
            semiMajor = candA;
            semiMinor = candB;
            angleRad = candTheta;
            currentSse = candSse;
            lambda = std::max(lambda * 0.3, 1e-12);

            if (std::sqrt(stepSq) < 1e-10 || improvement <= 1e-12 * (1.0 + currentSse)) {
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
    result.semiMajor = semiMajor;
    result.semiMinor = semiMinor;
    result.angleRad = angleRad;
    result.rmsError = std::sqrt(currentSse / static_cast<double>(n));
    result.iterations = usedIterations;
    return result;
}

} // namespace articulus
