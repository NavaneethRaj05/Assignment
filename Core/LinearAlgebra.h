#ifndef CORE_LINEAR_ALGEBRA_H
#define CORE_LINEAR_ALGEBRA_H

#include <vector>

namespace articulus {
namespace linalg {

//! Solve dense square linear system A * x = b using Gaussian elimination with scaled partial pivoting.
//! Returns false if the matrix is singular within tolerance.
bool solveLinearSystem(std::vector<std::vector<double>> A,
                       std::vector<double> b,
                       std::vector<double>& x,
                       double singularityTol = 1e-12);

//! Solve Levenberg-Marquardt normal equations:
//! (J^T * J + lambda * diag(max(J^T * J, minDiag))) * delta = -J^T * r
bool solveDampedNormalEquations(const std::vector<std::vector<double>>& JtJ,
                                const std::vector<double>& Jtr,
                                double lambda,
                                std::vector<double>& delta);

//! Invert a 3x3 matrix. Returns false if determinant is near zero.
bool invert3x3(const double m[3][3], double invOut[3][3], double tol = 1e-14);

//! Compute the 3x3 matrix product C = A * B.
void multiply3x3(const double A[3][3], const double B[3][3], double C[3][3]);

//! Compute the nullspace unit vector of a rank-deficient 3x3 matrix A
//! (i.e. unit eigenvector corresponding to the smallest eigenvalue of A^T * A).
void smallestRightSingularVector3x3(const double A[3][3], double outVec[3]);

//! Solve all real roots of lambda^3 - t1*lambda^2 + t2*lambda - t3 = 0.
//! Returns the count of real roots written to outRoots (1 to 3).
int solveDepressedCubicRealRoots(double t1, double t2, double t3, double outRoots[3]);

} // namespace linalg
} // namespace articulus

#endif // CORE_LINEAR_ALGEBRA_H
