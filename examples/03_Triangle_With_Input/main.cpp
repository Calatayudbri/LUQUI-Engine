#include "WindowSystem.hpp"
#include "Window.hpp"
#include "Input.hpp"
#include "Figure.hpp"
#include "Shader.hpp"
#include "Program.hpp"

int main(int argc, char** argv) {
    glfwInit();
    auto window = Window::make(640, 480, "LUQUI");
    if (nullptr == window->window) {
        return -1;
    }

    window->setCurrentWindowActive();

    // Crear shaders básicos para el triángulo
    Shader vertexShader(Shader::kShaderType_Vertex, "../data/Shaders/simple.vs");
    Shader fragmentShader(Shader::kShaderType_Fragment, "../data/Shaders/simple.fs");
    Program simpleProgram(&vertexShader, &fragmentShader);

    std::vector<Figure::Vec2> customVertices = {
          { -0.3f, -0.3f },
          { 0.3f, -0.3f },
          { 0.0f, 0.6f }
    };

    Figure triangle(customVertices);
    triangle.setOffset({ 0.0f, 0.0f });

    static Input input(window->window);

    /* Loop hasta que el usuario cierre la ventana */
    while (!window->isOpen())
    {
        triangle.moveFigure(input);

        window->clear();

        // Usar el shader program
        simpleProgram.use();
        triangle.drawFigure();

        window->render();
    }

    glfwTerminate();
    return 0;
}