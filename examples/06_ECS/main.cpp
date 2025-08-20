#include <GL/glew.h>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // perspective
#include <glm/gtc/type_ptr.hpp>

#include <stdlib.h>

#include "WindowSystem.hpp"
#include "Window.hpp"
#include "Input.hpp"
#include "ECS/Component.hpp"
#include "ECS/System.hpp"
#include "ECS/ECSManager.hpp"
#include "Imgui.hpp"


int main() {
  auto WS = WindowSystem::make();
  auto window = Window::make(1280, 1040, "LUQUI");
  if (nullptr == window->window) {
    return -1;
  }
  srand((unsigned int)time(NULL));
  window->setCurrentWindowActive();

  // Declaramos un gestor de input asociado a la ventana en activo.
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
  AnimationSystem animationSystem;
  InputSystem inputSystem;

  // Crear listas de componentes
  ecsmanager.addComponentType<TransformComponent>();
  ecsmanager.addComponentType<NameComponent>();
  ecsmanager.addComponentType<InputComponent>();
  ecsmanager.addComponentType<ScriptComponent>();
  ecsmanager.addComponentType<RenderComponent>();
  ecsmanager.addComponentType<CameraComponent>();

  Entity CameraEntity = ecsmanager.createEntity();
  ecsmanager.addComponent<CameraComponent>(CameraEntity);
  ecsmanager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
    camera.position = glm::vec3(0.0f, 0.0f, 5.0f); // Nueva posición
    camera.updateViewMatrix(); // Actualizar la matriz de vista
    });
  ecsmanager.addComponent<InputComponent>(CameraEntity);
  ecsmanager.addComponent<NameComponent>(CameraEntity);
  ecsmanager.editComponent<NameComponent>(CameraEntity, [](NameComponent& name) {name.active = true; name.name = "Camera"; });

  std::shared_ptr<Model> cube_model = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
  // Creamos entidades y modificamos sus componentes.

  Entity entity1 = ecsmanager.createEntity();
  ecsmanager.addComponent<NameComponent>(entity1);
  ecsmanager.editComponent<NameComponent>(entity1, [](NameComponent& name) {name.name = "Model 1"; });
  ecsmanager.addComponent<TransformComponent>(entity1);
  ecsmanager.editComponent<TransformComponent>(entity1, [](TransformComponent& transform)
    {int x = rand() % 100;
  int y = rand() % 100;
  int dirx = rand() % 2;
  if (0 == dirx)
    dirx = -1;
  int diry = rand() % 2;
  if (0 == diry)
    diry = -1;
  //transform.position.x = (float)x * (float)dirx;      // Modificar la posición X
  transform.position.x = 2.0f;      // Modificar la posición X
  //transform.position.y = (float)x * (float)dirx;      // Modificar la posición X
  transform.position.y = 0.0f;      // Modificar la posición Y
  transform.position.z = 0.0f;
  transform.scale = { 1.0f, 1.0f, 1.0f }; });                // Cambiar el escalado})
  ecsmanager.addComponent<RenderComponent>(entity1);
  ecsmanager.editComponent<RenderComponent>(entity1, [&cube_model](RenderComponent& modelComp) {
    modelComp.model = cube_model;
    });

  Entity model2 = ecsmanager.createEntity();
  ecsmanager.addComponent<NameComponent>(model2);
  ecsmanager.editComponent<NameComponent>(model2, [](NameComponent& name) {name.name = "Model 2"; });
  ecsmanager.addComponent<TransformComponent>(model2);
  ecsmanager.editComponent<TransformComponent>(model2, [](TransformComponent& transform)
    {int x = rand() % 100;
  int y = rand() % 100;
  int dirx = rand() % 2;
  if (0 == dirx)
    dirx = -1;
  int diry = rand() % 2;
  if (0 == diry)
    diry = -1;
  transform.position.x = -2.0f;
  //transform.position.x = (float)x * (float)dirx;      // Modificar la posición X
  //transform.position.y = (float)y * (float)diry;      // Modificar la posición Y
  transform.position.y = 0.0f;
  transform.position.z = 0.0f;
  transform.scale = { 1.0f, 1.0f, 1.0f }; });                // Cambiar el escalado})
  ecsmanager.addComponent<RenderComponent>(model2);
  ecsmanager.editComponent<RenderComponent>(model2, [&cube_model](RenderComponent& modelComp) {
    modelComp.model = cube_model;
    });

  LuquiImgui imgui = LuquiImgui::LuquiImgui(&window.value());
  glm::mat4x4 model, view, projection;

  std::cout << "Total entities: " << ecsmanager.get_nextEntity() - 1 << std::endl;
  // Ciclo del juego
  while (!window->isOpen()) {
    imgui.NewFrame();

    ///Rendering//
    glEnable(GL_COLOR_BUFFER_BIT);

    ///* Render here */
    glClearColor(0.5, 0.5, 0.5, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    model = glm::mat4(1.0f);
    view = glm::mat4(1.0f);
    projection = glm::mat4(1.0f);

    //auto modelTransform = ecsmanager.getComponent<TransformComponent>(modelEntity);

    for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
      if (!ecsmanager.isEntityAlive(entity)) continue;
      // Gestion de camara
      auto cameraComponent = ecsmanager.getComponent<CameraComponent>(entity);
      if (cameraComponent) {
        auto inputComponent = ecsmanager.getComponent<InputComponent>(entity);
        inputSystem.updateFlyCam(inputComponent.value(), cameraComponent.value(), input, 0.016f);
        cameraComponent.value()->updateViewMatrix();
        cameraComponent.value()->updateProjectionMatrix();
        view = cameraComponent.value()->view;
        projection = cameraComponent.value()->projection;
      }
        program.setmat4("view", view);
        program.setmat4("projection", projection);
    }
      renderSystem.RenderScene(ecsmanager, program, model, view, projection);

    imgui.EntityWindows(ecsmanager);
    imgui.Render();
    window->render();

  }

  window->~Window();
  return 0;
}
