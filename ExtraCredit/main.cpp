#include "EllipseFitCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    std::cout << "Extra Credit - Best-Fit Ellipse\n"
              << "  Left-click point : Toggle grid point between gray and blue\n"
              << "  G                : Generate best-fit ellipse\n"
              << "  C                : Clear grid and ellipse\n"
              << "  ESC              : Exit\n" << std::endl;

    articulus::EllipseFitCanvas* canvas = new articulus::EllipseFitCanvas();
    canvas->create(500, 500, "Extra Credit - Best-Fit Ellipse");
    glutMainLoop();
    return 0;
}
