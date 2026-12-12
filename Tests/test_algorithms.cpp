#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "EllipseFitter.h"
#include "GridState.h"
#include "GridViewport.h"
#include "LinearAlgebra.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

const double kPi = 3.14159265358979323846;

int gTotalTests = 0;
int gFailedTests = 0;

void check(bool condition, const char* expr, const char* file, int line)
{
    ++gTotalTests;
    if (!condition) {
        ++gFailedTests;
        std::cerr << "[FAIL] " << file << ":" << line << " -> " << expr << std::endl;
    }
}

#define EXPECT_TRUE(cond) check((cond), #cond, __FILE__, __LINE__)
#define EXPECT_NEAR(actual, expected, tol) \
    check(std::abs((actual) - (expected)) <= (tol), #actual " ~= " #expected, __FILE__, __LINE__)

void testGridViewportSeparationAndIsotropy()
{
    articulus::GridViewport vp(20, 1.0);
    vp.updateCanvasSize(800, 400);

    // Logical distances along X and Y must map to identical pixel lengths even on 2:1 window.
    const articulus::Point2D p00 = vp.gridToCanvas(articulus::Point2D(0.0, 0.0));
    const articulus::Point2D p10 = vp.gridToCanvas(articulus::Point2D(1.0, 0.0));
    const articulus::Point2D p01 = vp.gridToCanvas(articulus::Point2D(0.0, 1.0));
    EXPECT_NEAR(p10.x - p00.x, p01.y - p00.y, 1e-9);

    // Continuous non-snapped round-trip
    const articulus::Point2D logical(12.37, 6.84);
    const articulus::Point2D pixel = vp.gridToCanvas(logical);
    const articulus::Point2D roundTrip = vp.canvasToGrid(pixel.x, pixel.y);
    EXPECT_NEAR(roundTrip.x, logical.x, 1e-9);
    EXPECT_NEAR(roundTrip.y, logical.y, 1e-9);

    // Hit test near (5, 7) vs miss between cells (5.5, 7.5)
    const articulus::Point2D nearCell = vp.gridToCanvas(articulus::Point2D(5.15, 6.9));
    articulus::GridCoord hit;
    EXPECT_TRUE(vp.hitTestGridPoint(nearCell.x, nearCell.y, hit, 0.45));
    EXPECT_TRUE(hit.col == 5 && hit.row == 7);

    const articulus::Point2D betweenCells = vp.gridToCanvas(articulus::Point2D(5.5, 7.5));
    EXPECT_TRUE(!vp.hitTestGridPoint(betweenCells.x, betweenCells.y, hit, 0.45));
}

void testCircleRasterizerMatchesBruteForceAndReference()
{
    // Reference circle matching Assignment.docx Figure 2
    const articulus::Point2D refCenter(12.5, 8.5);
    const double refRadius = 6.2;
    const articulus::RasterizedCircle ref = articulus::CircleRasterizer::rasterize(refCenter, refRadius);

    EXPECT_TRUE(ref.hasBoundingCircles);
    EXPECT_TRUE(ref.points.size() == 52);
    EXPECT_TRUE(ref.innerRadius <= refRadius && ref.outerRadius >= refRadius);

    for (std::size_t i = 0; i < ref.points.size(); ++i) {
        const articulus::Point2D pt(static_cast<double>(ref.points[i].col),
                                    static_cast<double>(ref.points[i].row));
        const double d = pt.distanceTo(refCenter);
        EXPECT_TRUE(std::abs(d - refRadius) <= 0.5 + 1e-9);
        EXPECT_TRUE(d >= ref.innerRadius - 1e-9 && d <= ref.outerRadius + 1e-9);
    }

    // Exhaustive verification of O(R) annulus scan against naive O(N^2) lattice scan
    const double centers[][2] = {
        { 9.5, 9.5 }, { 0.25, 0.3 }, { 19.4, 18.7 }, { 10.123, 4.789 }, { -0.5, 10.0 }
    };
    const double radii[] = { 0.0, 0.4, 0.8, 1.5, 3.25, 7.77, 15.3 };

    for (int ci = 0; ci < 5; ++ci) {
        for (int ri = 0; ri < 7; ++ri) {
            const articulus::Point2D c(centers[ci][0], centers[ci][1]);
            const double r = radii[ri];
            const articulus::RasterizedCircle fast = articulus::CircleRasterizer::rasterize(c, r, 20, 0.5);

            std::vector<articulus::GridCoord> brute;
            for (int row = 0; row < 20; ++row) {
                for (int col = 0; col < 20; ++col) {
                    const double d = c.distanceTo(articulus::Point2D(static_cast<double>(col),
                                                                     static_cast<double>(row)));
                    if (std::abs(d - r) <= 0.5 + 1e-12) {
                        brute.push_back(articulus::GridCoord(col, row));
                    }
                }
            }

            if (!brute.empty()) {
                EXPECT_TRUE(fast.points.size() == brute.size());
                for (std::size_t k = 0; k < brute.size(); ++k) {
                    EXPECT_TRUE(fast.points[k] == brute[k]);
                }
            } else {
                // Tiny radius fallback inside grid should still pick at least one nearest point
                EXPECT_TRUE(!fast.points.empty());
            }
        }
    }
}

void testCircleFitterExactPartialAndDegenerate()
{
    // Exact circle on a 60-degree partial arc
    std::vector<articulus::Point2D> arc;
    for (int i = 0; i < 8; ++i) {
        const double angle = 0.2 + static_cast<double>(i) * (kPi / 24.0);
        arc.push_back(articulus::Point2D(8.35 + 6.4 * std::cos(angle),
                                         11.25 + 6.4 * std::sin(angle)));
    }
    const articulus::CircleFitResult arcFit = articulus::CircleFitter::fit(arc);
    EXPECT_TRUE(arcFit.succeeded());
    EXPECT_NEAR(arcFit.center.x, 8.35, 1e-7);
    EXPECT_NEAR(arcFit.center.y, 11.25, 1e-7);
    EXPECT_NEAR(arcFit.radius, 6.4, 1e-7);
    EXPECT_NEAR(arcFit.rmsError, 0.0, 1e-8);

    // Round-trip: rasterize a circle on the 20x20 lattice, then recover it via CircleFitter
    const articulus::Point2D origCenter(11.3, 8.7);
    const double origRadius = 6.1;
    const articulus::RasterizedCircle rast = articulus::CircleRasterizer::rasterize(origCenter, origRadius);
    std::vector<articulus::Point2D> rastPts;
    for (std::size_t i = 0; i < rast.points.size(); ++i) {
        rastPts.push_back(articulus::Point2D(static_cast<double>(rast.points[i].col),
                                             static_cast<double>(rast.points[i].row)));
    }
    const articulus::CircleFitResult recovered = articulus::CircleFitter::fit(rastPts);
    EXPECT_TRUE(recovered.succeeded());
    EXPECT_NEAR(recovered.center.x, origCenter.x, 0.25);
    EXPECT_NEAR(recovered.center.y, origCenter.y, 0.25);
    EXPECT_NEAR(recovered.radius, origRadius, 0.25);

    // Two points -> diametric circle
    std::vector<articulus::Point2D> twoPts;
    twoPts.push_back(articulus::Point2D(2.0, 4.0));
    twoPts.push_back(articulus::Point2D(8.0, 12.0));
    const articulus::CircleFitResult twoFit = articulus::CircleFitter::fit(twoPts);
    EXPECT_TRUE(twoFit.succeeded());
    EXPECT_NEAR(twoFit.center.x, 5.0, 1e-9);
    EXPECT_NEAR(twoFit.center.y, 8.0, 1e-9);
    EXPECT_NEAR(twoFit.radius, 5.0, 1e-9);

    // Collinear points -> graceful rejection
    std::vector<articulus::Point2D> linePts;
    for (int i = 0; i < 6; ++i) {
        linePts.push_back(articulus::Point2D(static_cast<double>(i), 2.0 * static_cast<double>(i) + 1.0));
    }
    const articulus::CircleFitResult lineFit = articulus::CircleFitter::fit(linePts);
    EXPECT_TRUE(lineFit.status == articulus::FitStatus::CollinearPoints);

    // Insufficient points
    std::vector<articulus::Point2D> onePt(1, articulus::Point2D(3.0, 4.0));
    EXPECT_TRUE(articulus::CircleFitter::fit(onePt).status == articulus::FitStatus::InsufficientPoints);
}

void testEllipseFitterRotatedPartialAndEdgeCases()
{
    const double cx = 9.6;
    const double cy = 10.4;
    const double a = 7.2;
    const double b = 3.4;
    const double theta = 38.0 * kPi / 180.0;

    std::vector<articulus::Point2D> ellPts;
    for (int i = 0; i < 10; ++i) {
        const double t = 0.15 + static_cast<double>(i) * 0.55;
        const double lx = a * std::cos(t);
        const double ly = b * std::sin(t);
        ellPts.push_back(articulus::Point2D(cx + lx * std::cos(theta) - ly * std::sin(theta),
                                            cy + lx * std::sin(theta) + ly * std::cos(theta)));
    }

    const articulus::EllipseFitResult ellFit = articulus::EllipseFitter::fit(ellPts);
    EXPECT_TRUE(ellFit.succeeded());
    EXPECT_NEAR(ellFit.center.x, cx, 1e-6);
    EXPECT_NEAR(ellFit.center.y, cy, 1e-6);
    EXPECT_NEAR(ellFit.semiMajor, a, 1e-6);
    EXPECT_NEAR(ellFit.semiMinor, b, 1e-6);
    EXPECT_NEAR(ellFit.angleRad, theta, 1e-6);
    EXPECT_NEAR(ellFit.rmsError, 0.0, 1e-7);

    // Exact circle points should recover a == b
    std::vector<articulus::Point2D> circlePts;
    for (int i = 0; i < 8; ++i) {
        const double t = static_cast<double>(i) * (2.0 * kPi / 8.0);
        circlePts.push_back(articulus::Point2D(10.0 + 5.0 * std::cos(t),
                                               10.0 + 5.0 * std::sin(t)));
    }
    const articulus::EllipseFitResult circAsEll = articulus::EllipseFitter::fit(circlePts);
    EXPECT_TRUE(circAsEll.succeeded());
    EXPECT_NEAR(circAsEll.center.x, 10.0, 1e-6);
    EXPECT_NEAR(circAsEll.center.y, 10.0, 1e-6);
    EXPECT_NEAR(circAsEll.semiMajor, 5.0, 1e-6);
    EXPECT_NEAR(circAsEll.semiMinor, 5.0, 1e-6);

    // Quantized partial ellipse on the 20x20 grid
    std::vector<articulus::Point2D> quantized;
    for (int i = 0; i < 12; ++i) {
        const double t = 0.2 * static_cast<double>(i);
        const double lx = a * std::cos(t);
        const double ly = b * std::sin(t);
        const double gx = std::floor(cx + lx * std::cos(theta) - ly * std::sin(theta) + 0.5);
        const double gy = std::floor(cy + lx * std::sin(theta) + ly * std::cos(theta) + 0.5);
        quantized.push_back(articulus::Point2D(gx, gy));
    }
    const articulus::EllipseFitResult quantFit = articulus::EllipseFitter::fit(quantized);
    EXPECT_TRUE(quantFit.succeeded());
    EXPECT_TRUE(quantFit.rmsError < 0.6);

    // Parallel lines (degenerate conic): must not produce NaN or crash
    std::vector<articulus::Point2D> parallelPts;
    for (int x = 6; x <= 10; ++x) {
        parallelPts.push_back(articulus::Point2D(static_cast<double>(x), 8.0));
        parallelPts.push_back(articulus::Point2D(static_cast<double>(x), 12.0));
    }
    const articulus::EllipseFitResult parallelFit = articulus::EllipseFitter::fit(parallelPts);
    if (parallelFit.succeeded()) {
        EXPECT_TRUE(parallelFit.semiMajor > 0.0 && parallelFit.semiMinor > 0.0);
        EXPECT_TRUE(parallelFit.semiMajor < 250.0);
    }
}

} // namespace

int main()
{
    testGridViewportSeparationAndIsotropy();
    testCircleRasterizerMatchesBruteForceAndReference();
    testCircleFitterExactPartialAndDegenerate();
    testEllipseFitterRotatedPartialAndEdgeCases();

    std::cout << "Ran " << gTotalTests << " checks, "
              << gFailedTests << " failed." << std::endl;
    return (gFailedTests == 0) ? 0 : 1;
}
