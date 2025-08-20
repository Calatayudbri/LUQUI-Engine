#include <stdlib.h>
#include "WindowSystem.hpp"
#include "Window.hpp"
#include "Input.hpp"
#include "Shader.hpp"
#include "Program.hpp"
#include "JobSystem.hpp"
#include "ModelLoader/Model.hpp"
#include "ModelLoader/Mesh.hpp"
#include "ECS/ECSManager.hpp"
#include "ECS/Component.hpp"
#include "ECS/System.hpp"
#include "Imgui.hpp"

void ChangeModel(ECSManager& ecs, Entity entity, JobSystem& js, int newIndex, std::vector<std::string> paths) {
  const std::string path = paths[newIndex]; // Captura por copia
  js.addJob(JobSystem::General, JobSystem::High, [&ecs, entity, path, &js]() {
    ecs.editComponent<RenderComponent>(entity, [path, &js](RenderComponent& rc) {
      rc.model = std::make_shared<Model>(path, js);
      });
    });
}

int main() {
  auto WS = WindowSystem::make();
  auto window = Window::make(1280, 1040, "LUQUI");
  if (nullptr == window->window) return -1;

  window->setCurrentWindowActive();
  Input input(window->window);

  // Shaders y programa
  Shader vertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/vertex.vs");
  Shader fragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/debug_shader_fragment.fs");
  Program program = Program(&vertex, &fragment);
  program.use();

  // Sistemas
  RenderSystem renderSystem;
  InputSystem inputSystem;
  JobSystem jobSystem(4); // 4 hilos para trabajos asíncronos

  int currentModelIndex = 0; // Índice del modelo actual
  const std::vector<std::string> modelsPath = {
      "../data/Models/cube/cube.obj",
      "../data/Models/Alduin/Alduin.obj",
  };


  ECSManager ecsManager;
  ecsManager.addComponentType<TransformComponent>();
  ecsManager.addComponentType<NameComponent>();
  ecsManager.addComponentType<RenderComponent>();
  ecsManager.addComponentType<CameraComponent>();
  ecsManager.addComponentType<InputComponent>();

  // Cámara
  Entity CameraEntity = ecsManager.createEntity();
  ecsManager.addComponent<CameraComponent>(CameraEntity);
  ecsManager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
    camera.position = glm::vec3(0.0f, 0.0f, 5.0f);
    camera.updateViewMatrix();
    });
  ecsManager.addComponent<InputComponent>(CameraEntity);

  // Entidad del modelo
  Entity modelEntity = ecsManager.createEntity();
  ecsManager.addComponent<TransformComponent>(modelEntity);
  ecsManager.addComponent<RenderComponent>(modelEntity);
  ecsManager.editComponent<TransformComponent>(modelEntity, [](TransformComponent& tr) {
    tr.position = glm::vec3(0.0f, 0.0f, -5.0f);
    tr.scale = glm::vec3(1.0f, 1.0f, 1.0f);
    });

  // Cargar primer modelo ASÍNCRONO
  ecsManager.editComponent<RenderComponent>(modelEntity, [&](RenderComponent& rc) {
    rc.model = std::make_shared<Model>("../data/Models/cube/cube.obj", jobSystem); // Constructor asíncrono
    });


  //auto changeModel = [&ecsManager, &currentModelIndex, modelsPath, &jobSystem, &modelEntity](int direction) {
  //  currentModelIndex = (currentModelIndex + direction + modelsPath.size()) % modelsPath.size();

  //  jobSystem.addJob(JobSystem::General, JobSystem::High,
  //    [&ecsManager, index = currentModelIndex, &modelEntity, modelsPath, &jobSystem]() { // Captura por copia el índice actual
  //      ecsManager.editComponent<RenderComponent>(modelEntity,
  //        [index, modelsPath, jobSystem](RenderComponent& rc) {
  //          rc.model = std::make_shared<Model>(modelsPath[index], jobSystem);
  //        });
  //    });
  //  };


  glm::mat4x4 model, view, projection;
  LuquiImgui imgui = LuquiImgui::LuquiImgui(&window.value());

  // Bucle principal
  while (!window->isOpen()) {
    glClearColor(0.5, 0.5, 0.5, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    model = glm::mat4(1.0f);
    view = glm::mat4(1.0f);
    projection = glm::mat4(1.0f);

    // 1. Actualizar modelos asíncronos
    auto renderComp = ecsManager.getComponent<RenderComponent>(modelEntity);
    if (renderComp && renderComp.value()->model) {
      auto& model = renderComp.value()->model;

      if (model->isDataLoaded() && !model->isGLResourcesCreated()) {
        model->createGLResources(); // Crear recursos GL en hilo principal
      }
    }

    // Dentro del bucle principal:
    if (input.isKeyDown(Input::KEY_LEFT)) {
      ChangeModel(ecsManager, modelEntity, jobSystem, 0, modelsPath); // Modelo anterior
    }
    if (input.isKeyDown(Input::KEY_RIGHT)) {
      ChangeModel(ecsManager, modelEntity, jobSystem, 1, modelsPath); // Modelo siguiente
      
    }

    // 3. Actualizar cámara
    auto cameraComp = ecsManager.getComponent<CameraComponent>(CameraEntity);
    auto inputComp = ecsManager.getComponent<InputComponent>(CameraEntity);
    if (inputComp) {
      inputSystem.updateFlyCam(*inputComp, *cameraComp, input, 0.016f);
      cameraComp.value()->updateViewMatrix();
      cameraComp.value()->updateProjectionMatrix();
      view = cameraComp.value()->view;
      projection = cameraComp.value()->projection;

    }
    // 4. Renderizar
    program.setmat4("view", cameraComp.value()->view);
    program.setmat4("projection", cameraComp.value()->projection);

    auto transform = ecsManager.getComponent<TransformComponent>(modelEntity);
    auto render = ecsManager.getComponent<RenderComponent>(modelEntity);
    if (transform && render) {
      //program.setmat4("model", model);
      if (render.value()->model && render.value()->model->isLoadComplete()) {
        renderSystem.RenderScene(ecsManager, program, model, view, projection);
      }
    }
    imgui.NewFrame();
    imgui.EntityWindows(ecsManager);
    imgui.Render();
    window->render();
  }
}