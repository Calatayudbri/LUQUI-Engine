#include <GL/glew.h>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>  // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // perspective
#include <glm/gtc/type_ptr.hpp>

#include <stdlib.h>

#include "WindowSystem.hpp"
#include "Window.hpp"
#include "Input.hpp"
#include "ECS/Component.hpp"
#include "ECS/System.hpp"
#include "ECS/ECSManager.hpp"


int main() {
  auto WS = WindowSystem::make();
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


  // Creamos un gestor de entidades
  ECSManager ecsmanager;

  // Declaramos los sistemas que se utilizarán en el programa.
  RenderSystem renderSystem;
  InputSystem inputSystem;

  // Crear listas de componentes
  ecsmanager.addComponentType<TransformComponent>();
  ecsmanager.addComponentType<NameComponent>();
  ecsmanager.addComponentType<InputComponent>();
  ecsmanager.addComponentType<RenderComponent>();
  ecsmanager.addComponentType<CameraComponent>();

  //Camera Entity
  Entity CameraEntity = ecsmanager.createEntity();
  ecsmanager.addComponent<CameraComponent>(CameraEntity);
  ecsmanager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
    camera.position = glm::vec3(0.0f, 0.0f, 5.0f); // Nueva posición
    camera.updateViewMatrix(); // Actualizar la matriz de vista
    });
  ecsmanager.addComponent<InputComponent>(CameraEntity);

  ecsmanager.editComponent<InputComponent>(CameraEntity, [](InputComponent& input) {
    input.active = true;
    input.followingMouse = true;
    });
  ecsmanager.addComponent<TransformComponent>(CameraEntity);
  ecsmanager.editComponent<TransformComponent>(CameraEntity, [](TransformComponent& tr) {
    tr.position = { 0.0f, 0.0f, 5.0f };
    });
  std::shared_ptr model = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");

  //Model Entity
  Entity modelEntity = ecsmanager.createEntity();
  ecsmanager.editComponent<TransformComponent>(modelEntity, [](TransformComponent& transform) {
    transform.position = { 0.0f, 0.0f, 0.0f };
    transform.scale = { 1.0f, 1.0f, 1.0f };
    });

  ecsmanager.editComponent<RenderComponent>(modelEntity, [&model](RenderComponent& modelComp) {
    modelComp.model = model;
    });


  // Ciclo del juego
  while (!window->isOpen()) {
    ///Rendering//
    glEnable(GL_COLOR_BUFFER_BIT);

    ///* Render here */
    glClearColor(0.5, 0.5, 0.5, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glm::mat4x4 model, view, projection;
    model = glm::mat4(1.0f);
    view = glm::mat4(1.0f);
    projection = glm::mat4(1.0f);



    for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
      if (!ecsmanager.isEntityAlive(entity)) continue;
      // Obtener referencias opcionales a los componentes
      auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);

      //Dibujado del modelo//
      auto modelOpt = ecsmanager.getComponent<RenderComponent>(entity);
      if (transformOpt && modelOpt) {
        renderSystem.drawModel(transformOpt.value(), modelOpt.value(), program);
      }
      // Gestion de camara
      auto inputComponentOpt = ecsmanager.getComponent<InputComponent>(entity);
      auto cameraComponent = ecsmanager.getComponent<CameraComponent>(entity);
      if (cameraComponent) {
        if (inputComponentOpt)
          inputSystem.updateFlyCam(inputComponentOpt.value(), cameraComponent.value(), input, 0.016f);
        model = glm::mat4(1.0f);
        auto modelTransform = ecsmanager.getComponent<TransformComponent>(modelEntity);
        // Aplica las transformaciones del modelo como antes
        if (modelTransform) {
          model = glm::translate(model, modelTransform.value()->position);
          //model = glm::rotate(model, glm::radians((float)glfwGetTime() * 10.0f), glm::vec3(0, 1, 0));
          model = glm::scale(model, modelTransform.value()->scale);
        }

        // Usa las matrices de la cámara del componente
        cameraComponent.value()->updateViewMatrix();
        cameraComponent.value()->updateProjectionMatrix();
        view = cameraComponent.value()->view;
        projection = cameraComponent.value()->projection;
      }
    }
    auto camera = ecsmanager.getComponent<CameraComponent>(CameraEntity).value();

    glEnable(GL_TEXTURE_2D);
    program.setmat4("view", view);
    program.setmat4("model", model);
    program.setmat4("projection", projection);

    window->render();
  }
  window->~Window();
  WS->~WindowSystem();
  return 0;
}
