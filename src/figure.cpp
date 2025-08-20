#include "Figure.hpp"
#include <iostream>

Figure::Figure() : offset({ 0.0f, 0.0f }), openglInitialized(false)
{
    vertices.push_back({ -0.5f, -0.5f });
    vertices.push_back({ 0.5f, -0.5f });
    vertices.push_back({ 0.0f, 0.5f });
    num_vertex = 3;
    setupOpenGL();
}

Figure::Figure(std::vector<Vec2>& customVertices) : offset({ 0.0f, 0.0f }), openglInitialized(false)
{
    setVertices(customVertices);
    setupOpenGL();
}

Figure::~Figure()
{
    if (openglInitialized) {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }
    vertices.clear();
}

void Figure::setupOpenGL()
{
    // Generar VAO y VBO
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    // Configurar VAO
    glBindVertexArray(VAO);

    // Configurar VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Configurar atributos de vértice
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Desvinculamos
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    openglInitialized = true;
    updateVertexBuffer();
}

void Figure::updateVertexBuffer()
{
    if (!openglInitialized) return;

    // Crear array con posiciones aplicando offset
    std::vector<float> vertexData;
    for (const auto& vertex : vertices) {
        vertexData.push_back(vertex.x + offset.x);
        vertexData.push_back(vertex.y + offset.y);
    }

    // Actualizar buffer
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), vertexData.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Figure::setVertices(std::vector<Vec2>& customVertices)
{
    vertices = customVertices;
    num_vertex = vertices.size();
    updateVertexBuffer();
}

void Figure::moveFigure(Input& input) {
    Vec2 currentOffset = getOffset();

    if (input.isKeyPressed(input.KEY_W)) {
        currentOffset.y += 0.01f;
    }
    if (input.isKeyPressed(input.KEY_S)) {
        currentOffset.y -= 0.01f;
    }
    if (input.isKeyPressed(input.KEY_A)) {
        currentOffset.x -= 0.01f;
    }
    if (input.isKeyPressed(input.KEY_D)) {
        currentOffset.x += 0.01f;
    }

    setOffset(currentOffset);
}

void Figure::setPosition(Vec2 position)
{
    this->position = position;
}

void Figure::setOffset(Vec2 newOffset)
{
    offset = newOffset;
    updateVertexBuffer(); // Actualizar buffer cuando cambie el offset
}

Figure::Vec2 Figure::getOffset()
{
    return offset;
}

void Figure::drawFigure()
{
    if (!openglInitialized) return;

    // Renderizado moderno usando VAO
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, num_vertex);
    glBindVertexArray(0);
}