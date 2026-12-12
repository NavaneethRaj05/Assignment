#include "LinearAlgebra.h"
#include <algorithm>
#include <cmath>

namespace articulus {
namespace linalg {

namespace {

const double kPi = 3.14159265358979323846;

double signedCubeRoot(double v)
{
    if (v == 0.0) {
        return 0.0;
    }
    const double root = std::pow(std::abs(v), 1.0 / 3.0);
    return (v < 0.0) ? -root : root;
}

} // namespace

bool solveLinearSystem(std::vector<std::vector<double>> A,
                       std::vector<double> b,
                       std::vector<double>& x,
                       double singularityTol)
{
    const std::size_t n = b.size();
    if (n == 0 || A.size() != n) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (A[i].size() != n) {
            return false;
        }
    }

    std::vector<double> rowScale(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        double maxAbs = 0.0;
        for (std::size_t j = 0; j < n; ++j) {
            maxAbs = std::max(maxAbs, std::abs(A[i][j]));
        }
        if (maxAbs <= singularityTol) {
            return false;
        }
        rowScale[i] = maxAbs;
    }

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivotRow = col;
        double bestRatio = -1.0;
        for (std::size_t row = col; row < n; ++row) {
            const double ratio = std::abs(A[row][col]) / rowScale[row];
            if (ratio > bestRatio) {
                bestRatio = ratio;
                pivotRow = row;
            }
        }

        if (bestRatio <= singularityTol) {
            return false;
        }

        if (pivotRow != col) {
            std::swap(A[pivotRow], A[col]);
            std::swap(b[pivotRow], b[col]);
            std::swap(rowScale[pivotRow], rowScale[col]);
        }

        const double pivot = A[col][col];
        for (std::size_t row = col + 1; row < n; ++row) {
            const double factor = A[row][col] / pivot;
            if (factor == 0.0) {
                continue;
            }
            A[row][col] = 0.0;
            for (std::size_t k = col + 1; k < n; ++k) {
                A[row][k] -= factor * A[col][k];
            }
            b[row] -= factor * b[col];
        }
    }

    x.assign(n, 0.0);
    for (std::size_t i = n; i-- > 0;) {
        double sum = b[i];
        for (std::size_t k = i + 1; k < n; ++k) {
            sum -= A[i][k] * x[k];
        }
        if (std::abs(A[i][i]) <= singularityTol) {
            return false;
        }
        x[i] = sum / A[i][i];
    }
    return true;
}

bool solveDampedNormalEquations(const std::vector<std::vector<double>>& JtJ,
                                const std::vector<double>& Jtr,
                                double lambda,
                                std::vector<double>& delta)
{
    const std::size_t n = Jtr.size();
    std::vector<std::vector<double>> A = JtJ;
    std::vector<double> rhs(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        const double diagScale = std::max(std::abs(A[i][i]), 1e-6);
        A[i][i] += lambda * diagScale;
        rhs[i] = -Jtr[i];
    }
    return solveLinearSystem(A, rhs, delta, 1e-14);
}

bool invert3x3(const double m[3][3], double invOut[3][3], double tol)
{
    const double c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1];
    const double c01 = -(m[1][0] * m[2][2] - m[1][2] * m[2][0]);
    const double c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];

    const double c10 = -(m[0][1] * m[2][2] - m[0][2] * m[2][1]);
    const double c11 = m[0][0] * m[2][2] - m[0][2] * m[2][0];
    const double c12 = -(m[0][0] * m[2][1] - m[0][1] * m[2][0]);

    const double c20 = m[0][1] * m[1][2] - m[0][2] * m[1][1];
    const double c21 = -(m[0][0] * m[1][2] - m[0][2] * m[1][0]);
    const double c22 = m[0][0] * m[1][1] - m[0][1] * m[1][0];

    const double det = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02;

    double maxEntry = 0.0;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            maxEntry = std::max(maxEntry, std::abs(m[i][j]));
        }
    }
    const double scale = maxEntry * maxEntry * maxEntry;
    if (scale <= 0.0 || std::abs(det) <= tol * scale) {
        return false;
    }

    const double invDet = 1.0 / det;
    invOut[0][0] = c00 * invDet; invOut[0][1] = c10 * invDet; invOut[0][2] = c20 * invDet;
    invOut[1][0] = c01 * invDet; invOut[1][1] = c11 * invDet; invOut[1][2] = c21 * invDet;
    invOut[2][0] = c02 * invDet; invOut[2][1] = c12 * invDet; invOut[2][2] = c22 * invDet;
    return true;
}

void multiply3x3(const double A[3][3], const double B[3][3], double C[3][3])
{
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

void smallestRightSingularVector3x3(const double A[3][3], double outVec[3])
{
    // Compute symmetric M = A^T * A and diagonalize via Jacobi rotations.
    double M[3][3];
    double V[3][3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += A[k][i] * A[k][j];
            }
            M[i][j] = sum;
            V[i][j] = (i == j) ? 1.0 : 0.0;
        }
    }

    for (int iter = 0; iter < 30; ++iter) {
        int p = 0;
        int q = 1;
        double maxOff = std::abs(M[0][1]);
        for (int i = 0; i < 3; ++i) {
            for (int j = i + 1; j < 3; ++j) {
                const double val = std::abs(M[i][j]);
                if (val > maxOff) {
                    maxOff = val;
                    p = i;
                    q = j;
                }
            }
        }
        if (maxOff <= 1e-15) {
            break;
        }

        const double diff = M[q][q] - M[p][p];
        double t = 1.0;
        if (std::abs(diff) > 1e-15) {
            const double phi = diff / (2.0 * M[p][q]);
            t = 1.0 / (std::abs(phi) + std::sqrt(phi * phi + 1.0));
            if (phi < 0.0) {
                t = -t;
            }
        }
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        const double tau = s / (1.0 + c);

        const double h = t * M[p][q];
        M[p][p] -= h;
        M[q][q] += h;
        M[p][q] = 0.0;
        M[q][p] = 0.0;

        for (int r = 0; r < 3; ++r) {
            if (r != p && r != q) {
                const double mrp = M[r][p];
                const double mrq = M[r][q];
                M[r][p] = M[p][r] = mrp - s * (mrq + tau * mrp);
                M[r][q] = M[q][r] = mrq + s * (mrp - tau * mrq);
            }
            const double vrp = V[r][p];
            const double vrq = V[r][q];
            V[r][p] = vrp - s * (vrq + tau * vrp);
            V[r][q] = vrq + s * (vrp - tau * vrq);
        }
    }

    int minIdx = 0;
    for (int i = 1; i < 3; ++i) {
        if (M[i][i] < M[minIdx][minIdx]) {
            minIdx = i;
        }
    }
    for (int r = 0; r < 3; ++r) {
        outVec[r] = V[r][minIdx];
    }
}

int solveDepressedCubicRealRoots(double t1, double t2, double t3, double outRoots[3])
{
    const double shift = t1 / 3.0;
    const double p = t2 - (t1 * t1) / 3.0;
    const double q = -(2.0 * t1 * t1 * t1) / 27.0 + (t1 * t2) / 3.0 - t3;

    if (std::abs(p) < 1e-14 && std::abs(q) < 1e-14) {
        outRoots[0] = shift;
        outRoots[1] = shift;
        outRoots[2] = shift;
        return 3;
    }

    const double halfQ = 0.5 * q;
    const double thirdP = p / 3.0;
    const double disc = halfQ * halfQ + thirdP * thirdP * thirdP;

    if (p < 0.0 && disc <= 0.0) {
        const double r = 2.0 * std::sqrt(-thirdP);
        double arg = (3.0 * q) / (2.0 * p) * std::sqrt(-3.0 / p);
        arg = std::max(-1.0, std::min(1.0, arg));
        const double phi = std::acos(arg) / 3.0;
        for (int k = 0; k < 3; ++k) {
            outRoots[k] = r * std::cos(phi - 2.0 * kPi * static_cast<double>(k) / 3.0) + shift;
        }
        return 3;
    }

    const double sqrtDisc = std::sqrt(std::max(0.0, disc));
    const double u = signedCubeRoot(-halfQ + sqrtDisc);
    const double v = signedCubeRoot(-halfQ - sqrtDisc);
    outRoots[0] = u + v + shift;
    if (disc < 1e-10 * (1.0 + std::abs(p) + std::abs(q))) {
        outRoots[1] = -0.5 * (u + v) + shift;
        return 2;
    }
    return 1;
}

} // namespace linalg
} // namespace articulus
