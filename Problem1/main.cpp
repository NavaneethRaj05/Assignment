#include "RasterizerCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    std::cout << "Problem 1 - Circle Rasterization\n"
              << "  Left-click & drag : Define circle center and radius\n"
              << "  Release           : Rasterize nearest grid points + inner/outer bounds\n"
              << "  C                 : Clear grid\n"
              << "  ESC               : Exit\n" << std::endl;

    articulus::RasterizerCanvas* canvas = new articulus::RasterizerCanvas();
    canvas->create(500, 500, "Problem 1 - Circle Rasterization");
    glutMainLoop();
    return 0;
}
