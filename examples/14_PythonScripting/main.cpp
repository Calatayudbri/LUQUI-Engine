#include <GL/glew.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <iostream>
#include <filesystem>
#include <Windows.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // perspective

#include "WindowSystem.hpp"
#include "window.hpp"
#include "Scripting/PythonScript.hpp"
#include "ECS/ECSManager.hpp"
#include "ECS/Component.hpp"
#include "ECS/System.hpp"
#include "Imgui.hpp"

float deltaTime = 0.0f; // Tiempo entre frames
float lastFrameTime = 0.0f; // Tiempo del frame anterior

int main() {
  auto WS = WindowSystem::make();
  auto window = Window::make(LUQUI_Window_Width, LUQUI_Window_Height, "LUQUI");
  if (nullptr == window->window) {
    return -1;
  }
  srand((unsigned int)time(NULL));
  window->setCurrentWindowActive();
  // Declaramos un gestor de input asociado a la ventana en activo.
  Input input(window->window);

  ///////START OF PROGRAM & SHADERS/////
  /** Creating shaders */
  Shader vertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/vertex.vs");

  Shader fragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/fragment.fs");

  /** Creating Program */
  Program program = Program(&vertex, &fragment);
  ///////END OF PROGRAM & SHADERS/////


  // Creamos un gestor de entidades
  ECSManager ecsmanager;

  // Declaramos los sistemas que se utilizar�n en el programa.
  RenderSystem renderSystem;
  InputSystem inputSystem;


  // Initialize the script system
  ScriptSystem scriptSystem;
  scriptSystem.initialize(ecsmanager);

  // Crear listas de componentes
  ecsmanager.addComponentType<TransformComponent>();
  ecsmanager.addComponentType<InputComponent>();
  ecsmanager.addComponentType<RenderComponent>();
  ecsmanager.addComponentType<LightComponent>();
  ecsmanager.addComponentType<CameraComponent>();
  ecsmanager.addComponentType<NameComponent>();
  ecsmanager.addComponentType<ScriptComponent>();

  //Camera Entity
  Entity CameraEntity = ecsmanager.createEntity();
  ecsmanager.addComponent<CameraComponent>(CameraEntity);
  ecsmanager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
    camera.position = glm::vec3(0.0f, 300.0f, 300.0f); // Nueva posición
    camera.updateViewMatrix(); // Actualizar la matriz de vista
    });

  ecsmanager.addComponent<InputComponent>(CameraEntity);
  ecsmanager.editComponent<InputComponent>(CameraEntity, [](InputComponent& input) {
    input.active = true;
    input.followingMouse = true;
    });

  ecsmanager.addComponent<TransformComponent>(CameraEntity);
  ecsmanager.editComponent<TransformComponent>(CameraEntity, [](TransformComponent& tr) {
    tr.position = { -200.0f, 130.0f, 40.0f };
    });

  ecsmanager.addComponent<NameComponent>(CameraEntity);
  ecsmanager.editComponent<NameComponent>(CameraEntity, [](NameComponent& cameraName) {
    cameraName.name = "Camera";
    });
  // Crear una entidad para la luz
  Entity lightEntity = ecsmanager.createEntity();

  ecsmanager.editComponent<LightComponent>(lightEntity, [](LightComponent& light) {
    light.type = LightType::Directional; // Tipo de luz (Point Light)
    light.color = glm::vec3(1.0f, 1.0f, 1.0f); // Color de la luz (RGB)
    light.direction = glm::vec3(1.0f, 1.0f, -0.5f);
    light.intensity = 2.0f; // Intensidad de la luz
    light.radius = 250.0f; // Radio de influencia de la luz
    });

  ecsmanager.editComponent<TransformComponent>(lightEntity, [](TransformComponent& light_tr) {
      light_tr.active = true;
      light_tr.position = glm::vec3(20.0f, 100.0f, 0.0f);
      });

  ecsmanager.addComponent<NameComponent>(lightEntity);
  ecsmanager.editComponent<NameComponent>(lightEntity, [](NameComponent& cameraName) {
    cameraName.name = "Directional Light";
    });


  //auto mesh = std::make_shared<Model>("../data/Models/Alduin/Alduin.obj", "alduin");
  auto cube_mesh = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
  ecsmanager.resources.push_back(cube_mesh);
  auto pyScript = std::make_shared<PythonScript>("../data/Scripts/rotate_object.py");

  // Crear la primera entidad para el modelo 1
  Entity modelEntity1 = ecsmanager.createEntity();

  ecsmanager.editComponent<TransformComponent>(modelEntity1, [](TransformComponent& transform) {
    transform.position = { 0.0f, 0.0f, 0.0f }; // Posición del primer modelo
    transform.scale = { 50.0f, 50.0f, 50.0f };
    });

  ecsmanager.editComponent<RenderComponent>(modelEntity1, [&](RenderComponent& modelComp) {
    modelComp.model = cube_mesh; // Cargar el primer modelo
    });

  ecsmanager.addComponent<ScriptComponent>(modelEntity1);
  ecsmanager.editComponent<ScriptComponent>(modelEntity1, [pyScript](ScriptComponent& script) {
    script.active = true;
    script.enableHotReload = true;
    script.script = pyScript;
    script.hotReloadCheckInterval = 1.0f;
    script.initialized = true;
    });
  //////////////////////////////////

  LuquiImgui LuquiImgui(&window.value());


  // Ciclo del juego
  while (!window->isOpen()) {
    float currentFrameTime = (float) glfwGetTime();

    // Calcular el delta time
    deltaTime = currentFrameTime - lastFrameTime;

    // Actualizar el tiempo del frame anterior
    lastFrameTime = currentFrameTime;

    LuquiImgui.NewFrame();

    //glEnable(GL_COLOR_BUFFER_BIT);
    for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity)
    {
      if (auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity))
      {
        //transformOpt.value()->rotation.y = rotation;
        RenderSystem::UpdateTransformMatrix(*transformOpt.value());
      }
    }
    scriptSystem.update(ecsmanager, deltaTime);
    // Limpiar la pantalla
    glClearColor(0.4f, 0.4f, 0.4f, 1.0f);
    glFrontFace(GL_CCW);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(true);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ZERO);


    LuquiImgui.EntityWindows(ecsmanager);

    program.use();
    glm::mat4x4 model, view, projection;
    model = glm::mat4(1.0f);
    view = glm::mat4(1.0f);
    projection = glm::mat4(1.0f);

    // Gestion de camara
    auto cameraComponent = ecsmanager.getComponent<CameraComponent>(CameraEntity);
    auto inputComp = ecsmanager.getComponent<InputComponent>(CameraEntity);
    if (cameraComponent) {
      if (inputComp)
        inputSystem.updateFlyCam(inputComp.value(), cameraComponent.value(), input, deltaTime);

      //cameraComponent.value()->updatePosition(transformOpt.value());
      //cameraComponent.value()->updateForward(transformOpt.value());
      // Usa las matrices de la cámara del componente
      cameraComponent.value()->updateViewMatrix();
      cameraComponent.value()->updateProjectionMatrix();
      view = cameraComponent.value()->view;
      projection = cameraComponent.value()->projection;
    }

    for (Entity Light_entity = 1; Light_entity < ecsmanager.get_nextEntity(); ++Light_entity) {
      // Configurar la luz en el shader
      if (!ecsmanager.isEntityAlive(Light_entity)) continue;
      auto lightOpt = ecsmanager.getComponent<LightComponent>(Light_entity);
      auto lightTransformOpt = ecsmanager.getComponent<TransformComponent>(Light_entity);
      if (!lightOpt.has_value()) continue;
      if (lightOpt && lightOpt.value()->type == LightType::Point) {
        //GLuint pointLightIntensityLoc = glGetUniformLocation(program.get_id(), "pointLightIntensity");
        program.setVec3("pointLightColor", lightOpt.value()->color);
        program.setVec3("pointLightPosition", lightTransformOpt.value()->position);
        program.setFloat("pointLightRadius", lightOpt.value()->radius);
        program.setInt("LightType", static_cast<int>(lightOpt.value()->type));
        //glUniform1f(pointLightIntensityLoc, lightOpt.value()->intensity);

      }
      if (lightOpt && lightOpt.value()->type == LightType::Spot) {
        program.setVec3("spotlightColor", lightOpt.value()->color);
        program.setVec3("spotlightPosition", lightTransformOpt.value()->position);
        program.setVec3("spotlightDirection", lightOpt.value()->direction);
        program.setFloat("spotlightIntensity", lightOpt.value()->intensity);
        program.setFloat("spotlightCutoff", lightOpt.value()->cutoff);
        program.setFloat("spotlightOuterCutoff", lightOpt.value()->outerCutoff);
        program.setInt("LightType", static_cast<int>(lightOpt.value()->type));
      }
      if (lightOpt && lightOpt.value()->type == LightType::Directional) {
        program.setVec3("directionalLightColor", lightOpt.value()->color);
        program.setVec3("directionalLightDirection", lightOpt.value()->direction);
        program.setFloat("directionalLightIntensity", lightOpt.value()->intensity);
        program.setInt("LightType", static_cast<int>(lightOpt.value()->type));
      }
      // Renderizar todas las entidades
      for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
        if (!ecsmanager.isEntityAlive(entity)) continue;
        if (ecsmanager.getComponent<LightComponent>(entity).has_value()) continue;
        // Obtener los componentes de la entidad
        auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
        auto modelOpt = ecsmanager.getComponent<RenderComponent>(entity);
        auto inputComponentOpt = ecsmanager.getComponent<InputComponent>(entity);

        if (transformOpt && modelOpt) {


          // Pasar la matriz de modelo al shader
          GLuint modelLoc = glGetUniformLocation(program.get_id(), "model");
          glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(transformOpt.value()->transform_matrix));

          // Dibujar el modelo
          renderSystem.drawModel(transformOpt.value(), modelOpt.value(), program);
        }




      }
      glBlendFunc(GL_ONE, GL_ONE);
      glDepthMask(false);
    }
    auto camera = ecsmanager.getComponent<CameraComponent>(CameraEntity).value();
    // Pasar las matrices de vista y proyección al shader
    GLuint viewLoc = glGetUniformLocation(program.get_id(), "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    GLuint projectionLoc = glGetUniformLocation(program.get_id(), "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    glDepthMask(true);
    glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);
    program.unuse();
    // Intercambiar buffers
    LuquiImgui.Render();
    window->render();
  }

  // Finalize the Python interpreter
  //PythonScript::finalizePythonInterpreter();
  pyScript->~PythonScript();
  scriptSystem.shutdown();

  window->~Window();
  WS->~WindowSystem();
  return 0;
}

