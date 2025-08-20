#include <GL/glew.h>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // perspective
#include <glm/gtc/type_ptr.hpp>

#include "WindowSystem.hpp"
#include "Window.hpp"
#include "Shader.hpp"
#include "Program.hpp"
#include "ModelLoader/Mesh.hpp"
#include "ModelLoader/Model.hpp"
#include "Input.hpp"
#include "common.hpp"

#include <iostream>



int main(int argc, char** argv) {
  auto ws = WindowSystem::make();
  auto window = Window::make(1280, 1040, "LUQUI");
  if (nullptr == window->window) {
    return -1;
  }
  srand((unsigned int)time(NULL));
  window->setCurrentWindowActive();
  Input input(window->window);
  /** Creating shaders */
  Shader vertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/vertex.vs");
  Shader fragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/debug_shader_fragment.fs");

  /** Creating Program */
  Program program = Program(&vertex, &fragment);
  program.use();


  /** Uploading Models to represent */

  std::shared_ptr<Model> tex_cube = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
  std::cout << "Model load error: " << glErrorString(glGetError()) << std::endl;



  /* Loop until the user closes the window */
  while (!window->isOpen())
  {
    glEnable(GL_COLOR_BUFFER_BIT);

    /* Render here */
    glClearColor(0.5, 0.5, 0.5, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glm::mat4x4 model, view, projection;
    model = glm::mat4(1.0f);
    view = glm::mat4(1.0f);
    projection = glm::mat4(1.0f);

    model = glm::rotate(model, glm::radians((float)glfwGetTime() * 10.0f), glm::vec3(0, 1, 0));
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -5.0f));
    projection = glm::perspective(glm::radians(45.0f), 640.0f / 480.0f, 0.1f, 100.f);


    glEnable(GL_TEXTURE_2D);
    program.setmat4("view", view);
    program.setmat4("model", model);
    program.setmat4("projection", projection);

   
    tex_cube->Draw(program);

    window->render();
  }

  window->~Window();
  ws->~WindowSystem();
  
  return 0;
}

