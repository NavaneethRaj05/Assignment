cmake_minimum_required(VERSION 3.10)
project(ArticulusAssignment CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(WIN32)
        add_compile_options(-Wno-unknown-pragmas -Wno-dll-attribute-on-redeclaration)
    endif()
endif()

# Pure C++ core algorithms (no GLUT dependency; usable directly by unit tests)
add_library(CoreAlgorithms STATIC
    Core/CircleFitter.cpp
    Core/CircleRasterizer.cpp
    Core/EllipseFitter.cpp
    Core/GridState.cpp
    Core/GridViewport.cpp
    Core/LinearAlgebra.cpp
)
target_include_directories(CoreAlgorithms PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Core)

# GLUT-based UI layer
add_library(CoreCanvas STATIC
    Core/Canvas.cpp
    Core/GridCanvas.cpp
)
target_link_libraries(CoreCanvas PUBLIC CoreAlgorithms)

if(WIN32)
    target_include_directories(CoreCanvas PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/GLUT)
    target_compile_definitions(CoreCanvas PUBLIC GLUT_DISABLE_ATEXIT_HACK)
    set(GLUT_LINK_LIBS
        ${CMAKE_CURRENT_SOURCE_DIR}/GLUT/glut32.lib
        opengl32
        glu32
        winmm
    )
else()
    find_package(OpenGL REQUIRED)
    find_package(GLUT REQUIRED)
    target_include_directories(CoreCanvas PUBLIC ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
    set(GLUT_LINK_LIBS ${GLUT_LIBRARIES} ${OPENGL_LIBRARIES})
endif()

function(add_assignment_app TARGET_NAME)
    add_executable(${TARGET_NAME} ${ARGN})
    target_link_libraries(${TARGET_NAME} PRIVATE CoreCanvas ${GLUT_LINK_LIBS})
    if(WIN32)
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/GLUT/glut32.dll"
            "$<TARGET_FILE_DIR:${TARGET_NAME}>/glut32.dll"
        )
    endif()
endfunction()

add_assignment_app(Problem1
    Problem1/main.cpp
    Problem1/RasterizerCanvas.cpp
)

add_assignment_app(Problem2
    Problem2/main.cpp
    Problem2/CircleFitCanvas.cpp
)

add_assignment_app(ExtraCredit
    ExtraCredit/main.cpp
    ExtraCredit/EllipseFitCanvas.cpp
)

add_executable(UnitTests Tests/test_algorithms.cpp)
target_link_libraries(UnitTests PRIVATE CoreAlgorithms)

enable_testing()
add_test(NAME CoreAlgorithmTests COMMAND UnitTests)
