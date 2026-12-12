#ifndef CORE_CANVAS_H
#define CORE_CANVAS_H

#include <cstdlib>
#include <memory>
#include <string>

#if defined(_WIN32)
# if defined(__MINGW32__) && !defined(_STDCALL_SUPPORTED)
#  define _STDCALL_SUPPORTED
# endif
# include "glut.h"
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

//! Canvas represents a 2D window with built-in support for drawing points, circles,
//! and ellipses, as well as receiving window refresh, resize, mouse, and keyboard events.
//! The canvas coordinate system origin is located in the upper left hand corner with the
//! X axis pointing right and the Y axis pointing down.
class Canvas
{
public:
    virtual ~Canvas();

    void create(GLuint width, GLuint height, const std::string& title);
    void reshape(GLuint width, GLuint height);

    virtual void display() = 0;
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    virtual void onMouseDrag(int x, int y) { (void)x; (void)y; }
    virtual void onResize(GLuint width, GLuint height) { (void)width; (void)height; }

    static Canvas& GetInstance();

protected:
    Canvas();
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    void refresh();
    void clear();
    void swapBuffers();

    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    void drawPointF(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue);
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    void drawCircleF(double cx,
                     double cy,
                     double radius,
                     GLubyte red,
                     GLubyte green,
                     GLubyte blue,
                     GLfloat lineWidth = 1.3f);
    void drawEllipseF(double cx,
                      double cy,
                      double semiMajor,
                      double semiMinor,
                      double angleRad,
                      GLubyte red,
                      GLubyte green,
                      GLubyte blue,
                      GLfloat lineWidth = 1.3f);

    static void SetInstance(Canvas* instance);

protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // CORE_CANVAS_H
