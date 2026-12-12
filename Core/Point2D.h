#ifndef CORE_POINT2D_H
#define CORE_POINT2D_H

#include <cmath>

namespace articulus {

//! Lightweight 2D point / vector in continuous space.
struct Point2D
{
    double x;
    double y;

    Point2D() : x(0.0), y(0.0) {}
    Point2D(double xVal, double yVal) : x(xVal), y(yVal) {}

    Point2D operator+(const Point2D& rhs) const
    {
        return Point2D(x + rhs.x, y + rhs.y);
    }

    Point2D operator-(const Point2D& rhs) const
    {
        return Point2D(x - rhs.x, y - rhs.y);
    }

    Point2D operator*(double scalar) const
    {
        return Point2D(x * scalar, y * scalar);
    }

    Point2D operator/(double scalar) const
    {
        return Point2D(x / scalar, y / scalar);
    }

    double dot(const Point2D& rhs) const
    {
        return x * rhs.x + y * rhs.y;
    }

    double normSquared() const
    {
        return x * x + y * y;
    }

    double norm() const
    {
        return std::sqrt(normSquared());
    }

    double distanceTo(const Point2D& other) const
    {
        return (*this - other).norm();
    }
};

//! Discrete lattice index inside the 20x20 grid.
struct GridCoord
{
    int col;
    int row;

    GridCoord() : col(0), row(0) {}
    GridCoord(int c, int r) : col(c), row(r) {}

    bool operator==(const GridCoord& rhs) const
    {
        return col == rhs.col && row == rhs.row;
    }
};

//! RGB color triplet (0..255 per channel).
struct ColorRgb
{
    unsigned char r;
    unsigned char g;
    unsigned char b;

    ColorRgb() : r(0), g(0), b(0) {}
    ColorRgb(unsigned char red, unsigned char green, unsigned char blue)
        : r(red), g(green), b(blue)
    {
    }
};

//! Shared color palette constants matching the assignment specification.
struct Palette
{
    static ColorRgb grayPoint()   { return ColorRgb(185, 185, 185); }
    static ColorRgb bluePoint()   { return ColorRgb(0, 0, 255); }
    static ColorRgb thickBlue()   { return ColorRgb(0, 0, 195); }
    static ColorRgb previewBlue() { return ColorRgb(70, 110, 220); }
    static ColorRgb thinRed()     { return ColorRgb(235, 0, 0); }
    static ColorRgb fitEllipse()  { return ColorRgb(0, 145, 70); }
};

} // namespace articulus

#endif // CORE_POINT2D_H
