#include "CircleFitCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    std::cout << "Problem 2 - Best-Fit Circle\n"
              << "  Left-click point : Toggle grid point between gray and blue\n"
              << "  G                : Generate best-fit circle\n"
              << "  C                : Clear grid and circle\n"
              << "  ESC              : Exit\n" << std::endl;

    articulus::CircleFitCanvas* canvas = new articulus::CircleFitCanvas();
    canvas->create(500, 500, "Problem 2 - Best-Fit Circle");
    glutMainLoop();
    return 0;
}
