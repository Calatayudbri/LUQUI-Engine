#ifndef __FIGURE__
#define __FIGURE__ 1

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include "Input.hpp"

class Figure {
public:
    struct Vec2 {
        float x, y;
    } position, offset;

    Figure();
    Figure(std::vector<Vec2>& customVertices);
    ~Figure();

    void setPosition(Vec2 position);
    void setOffset(Vec2 offset);
    Vec2 getOffset();
    void drawFigure();
    void setVertices(std::vector<Vec2>& customVertices);
    void moveFigure(Input& input);

private:
    std::vector<Vec2> vertices;
    int num_vertex;

    // OpenGL objects para renderizado moderno
    GLuint VAO, VBO;
    bool openglInitialized;

    void setupOpenGL();
    void updateVertexBuffer();
};

#endif