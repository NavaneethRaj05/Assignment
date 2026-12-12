#include "Canvas.h"
#include <algorithm>
#include <cmath>

namespace {

const double kTwoPi = 6.28318530717958647692;
const GLfloat kDefaultPointSize = 10.0f;
const GLfloat kDefaultLineWidth = 1.3f;

int computeCircleSegmentCount(double maxRadiusPx)
{
    const int estimated = static_cast<int>(maxRadiusPx * 1.5) + 48;
    return std::max(72, std::min(360, estimated));
}

} // namespace

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPointF(static_cast<double>(cx), static_cast<double>(cy), red, green, blue);
}

void Canvas::drawPointF(double cx, double cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(static_cast<double>(_height) - cy);
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(static_cast<GLfloat>(cx) + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<double>(cx),
                static_cast<double>(cy),
                static_cast<double>(radius),
                red,
                green,
                blue,
                kDefaultLineWidth);
}

void Canvas::drawCircleF(double cx,
                         double cy,
                         double radius,
                         GLubyte red,
                         GLubyte green,
                         GLubyte blue,
                         GLfloat lineWidth)
{
    drawEllipseF(cx, cy, radius, radius, 0.0, red, green, blue, lineWidth);
}

void Canvas::drawEllipseF(double cx,
                          double cy,
                          double semiMajor,
                          double semiMinor,
                          double angleRad,
                          GLubyte red,
                          GLubyte green,
                          GLubyte blue,
                          GLfloat lineWidth)
{
    if (semiMajor <= 0.0 && semiMinor <= 0.0) {
        return;
    }

    const double maxRadius = std::max(semiMajor, semiMinor);
    const int numSlices = computeCircleSegmentCount(maxRadius);
    const double deltaAngle = kTwoPi / static_cast<double>(numSlices);
    const double cosTheta = std::cos(angleRad);
    const double sinTheta = std::sin(angleRad);

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < numSlices; ++i) {
        const double t = static_cast<double>(i) * deltaAngle;
        const double localX = semiMajor * std::cos(t);
        const double localY = semiMinor * std::sin(t);
        const double screenX = cx + localX * cosTheta - localY * sinTheta;
        const double screenY = cy + localX * sinTheta + localY * cosTheta;
        const double glY = static_cast<double>(_height) - screenY;
        glVertex2f(static_cast<GLfloat>(screenX) + 0.5f, static_cast<GLfloat>(glY) + 0.5f);
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    onResize(width, height);
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

namespace {

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    if (width > 0 && height > 0) {
        Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
    }
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseDrag(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

} // namespace

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;

    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(kDefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);

    Canvas::SetInstance(this);
    onResize(width, height);
}
