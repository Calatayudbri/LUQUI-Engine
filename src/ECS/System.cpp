#include "ECS/System.hpp"
#include <iostream>
#include "glm/glm.hpp"
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale
#include <glm/ext/matrix_clip_space.hpp> // perspective
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <Input.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/embed.h>
#include <GL/glew.h>


void InitShadowForLight(LightComponent& light) {
  const unsigned int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;

  if (light.shadowInitialized) {
    if (light.cubeDepthMapFBO != 0) {
      glDeleteFramebuffers(1, &light.cubeDepthMapFBO);
      light.cubeDepthMapFBO = 0;
    }
    if (light.cubeDepthMap != 0) {
      glDeleteTextures(1, &light.cubeDepthMap);
      light.cubeDepthMap = 0;
    }
    if (light.depthMapFBO != 0) {
      glDeleteFramebuffers(1, &light.depthMapFBO);
      light.depthMapFBO = 0;
    }
    if (light.depthMap != 0) {
      glDeleteTextures(1, &light.depthMap);
      light.depthMap = 0;
    }
    light.shadowInitialized = false;
  }

  if (light.type == LightType::Point) {
    glGenTextures(1, &light.cubeDepthMap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, light.cubeDepthMap);
    for (unsigned int i = 0; i < 6; ++i)
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT,
        SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &light.cubeDepthMapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, light.cubeDepthMapFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, light.cubeDepthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
  else {
    glGenFramebuffers(1, &light.depthMapFBO);
    glGenTextures(1, &light.depthMap);
    glBindTexture(GL_TEXTURE_2D, light.depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
      SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, light.depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, light.depthMap, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }

  light.shadowInitialized = true;
}


RenderSystem::RenderSystem()
{
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // Fondo gris oscuro
  // Configurar la matriz de proyección (ortográfica para simplicidad)

  //glMatrixMode(GL_PROJECTION);
  //glLoadIdentity();
  //glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

  //// Configurar la matriz de modelo/vista
  //glMatrixMode(GL_MODELVIEW);
  //glLoadIdentity();
}

void RenderSystem::update(const std::vector<TransformComponent>& transforms, const std::vector<RenderComponent>& renders)
{
  if (transforms.size() != renders.size()) {
    std::cout << "Error: transforms y renders no tienen el mismo tamaño.";
    return;
  }
  for (size_t i = 0; i < renders.size(); ++i) {
    const TransformComponent& transform = transforms[i];
    const RenderComponent& render = renders[i];

    Entity entity = static_cast<Entity>(i);

    renderEntity(entity, transform, render);
  }
}

void RenderSystem::renderEntity(Entity entity, const TransformComponent& transform, const RenderComponent& render)
{
  std::cout << "Rendering entity " << entity << " at position ("
    << transform.position.x << ", " << transform.position.y << ", " << transform.position.z
    << ".\n";
}

void RenderSystem::RenderScene(ECSManager& ecsmanager, Program& program, glm::mat4x4& model, glm::mat4x4& view, glm::mat4x4& projection)
{
  for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
    if (!ecsmanager.isEntityAlive(entity)) continue;

    if (ecsmanager.getComponent<LightComponent>(entity).has_value()) continue;
    // Obtener los componentes de la entidad
    auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
    auto modelOpt = ecsmanager.getComponent<RenderComponent>(entity);

    if (transformOpt && modelOpt) {
      if (!modelOpt.value()->active) continue;
      UpdateTransformMatrix(*transformOpt.value());
      // Pasar la matriz de modelo al shader
      program.setmat4("model", transformOpt.value()->transform_matrix);
      /*GLuint modelLoc = glGetUniformLocation(program.get_id(), "model");
      glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(transformOpt.value()->transform_matrix));*/
      // Dibujar el modelo
      drawModel(transformOpt.value(), modelOpt.value(), program);
    }
  }
}

void RenderSystem::RenderShadowPass(ECSManager& ecsmanager, Program& shadow_program, Program& pointShadowProgram, Program& main_program, Entity CameraEntity, Entity Light_entity, glm::mat4& lightProjection, glm::mat4& lightView, glm::mat4& lightSpaceMatrix)
{
  auto lightOpt = ecsmanager.getComponent<LightComponent>(Light_entity);
  auto cameraComponent = ecsmanager.getComponent<CameraComponent>(CameraEntity);
  auto lightTr = ecsmanager.getComponent<TransformComponent>(Light_entity);

  std::vector<glm::mat4> shadowTransforms;

  // Configuración de matrices de luz según el tipo
  switch (lightOpt.value()->type) {
  case LightType::Directional: {
    glm::vec3 camera_target = cameraComponent.value()->position + cameraComponent.value()->front * 10.0f;
    lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f,
      lightOpt.value()->nearPlane, lightOpt.value()->farPlane);
    lightView = glm::lookAt(camera_target - lightOpt.value()->direction,
      camera_target, cameraComponent.value()->up);
    break;
  }
  case LightType::Spot: {
    lightProjection = glm::perspective(glm::radians(lightOpt.value()->fov), 1.0f,
      lightOpt.value()->nearPlane, lightOpt.value()->farPlane);
    lightView = glm::lookAt(lightTr.value()->position - lightOpt.value()->direction,
      lightTr.value()->position, glm::vec3(0.0f, 0.0f, 1.0f));
    break;
  }
  case LightType::Point: {
    glm::vec3 lightPos = lightTr.value()->position;
    glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, lightOpt.value()->farPlane);
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(-1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 1.0, 0.0), glm::vec3(0.0, 0.0, 1.0)));
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(0.0, -1.0, 0.0), glm::vec3(0.0, 0.0, -1.0)));
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, 1.0), glm::vec3(0.0, -1.0, 0.0)));
    shadowTransforms.push_back(shadowProj *
      glm::lookAt(lightPos, lightPos + glm::vec3(0.0, 0.0, -1.0), glm::vec3(0.0, -1.0, 0.0)));
    break;
  }
  }

  lightSpaceMatrix = lightProjection * lightView;


  // Configuración del viewport y framebuffer
  glViewport(0, 0, main_program.get_SHADOW_WIDTH(), main_program.get_SHADOW_HEIGHT());

  InitShadowForLight(*lightOpt.value());
  if (lightOpt.value()->type == LightType::Point) {
    glBindFramebuffer(GL_FRAMEBUFFER, lightOpt.value()->cubeDepthMapFBO);
  }
  else {
    glBindFramebuffer(GL_FRAMEBUFFER, lightOpt.value()->depthMapFBO);
  }


  glClear(GL_DEPTH_BUFFER_BIT);

  // Renderizado según el tipo de luz
  if (lightOpt.value()->type == LightType::Point) {
    pointShadowProgram.use();
    for (unsigned int i = 0; i < 6; i++) {
      pointShadowProgram.setmat4("shadowMatrices[" + std::to_string(i) + "]", shadowTransforms[i]);
    }
    pointShadowProgram.setVec3("lightPos", lightTr.value()->position);
    pointShadowProgram.setFloat("far_plane", lightOpt.value()->farPlane);
    RenderScene(ecsmanager, pointShadowProgram, glm::mat4(1.0f), cameraComponent.value()->view, glm::mat4(1.0f));
    pointShadowProgram.unuse();
  }
  else {
    shadow_program.use();
    shadow_program.setmat4("lightSpaceMatrix", lightSpaceMatrix);
    RenderScene(ecsmanager, shadow_program, glm::mat4(1.0f), cameraComponent.value()->view, glm::mat4(1.0f));
    shadow_program.unuse();
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

void RenderSystem::SetupLightProperties(Program& program, const LightComponent& light, glm::mat4& lightSpaceMatrix, const TransformComponent& light_tr)
{
  program.use();

  switch (light.type) {
  case LightType::Point:
    program.setVec3("pointLightColor", light.color);
    program.setVec3("pointLightPosition", light_tr.position);
    program.setFloat("pointLightRadius", light.radius);
    program.setInt("LightType", static_cast<int>(light.type));
    break;

  case LightType::Spot:
    program.setVec3("spotlightColor", light.color);
    program.setVec3("spotlightPosition", light_tr.position);
    program.setVec3("spotlightDirection", light.direction);
    //program.setFloat("spotlightIntensity", light.intensity);
    program.setFloat("spotlightCutoff", light.cutoff);
    program.setFloat("spotlightOuterCutoff", light.outerCutoff);
    program.setFloat("spotLightRadius", light.radius);
    program.setInt("LightType", static_cast<int>(light.type));
    break;

  case LightType::Directional:
    program.setVec3("directionalLightColor", light.color);
    program.setVec3("directionalLightDirection", light.direction);
    program.setFloat("directionalLightIntensity", light.intensity);
    program.setVec3("directionLightPosition", light_tr.position);
    program.setInt("LightType", static_cast<int>(light.type));
    break;
  }

  // Configurar el shadow cubemap en el shader principal
  if (light.type == LightType::Point) {
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, light.cubeDepthMap);
    program.setInt("shadowCubemap", 1);
    program.setFloat("far_plane", light.farPlane);
  }
  else
  {
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, light.depthMap);
    program.setInt("shadowMap", 2);
    program.setmat4("lightSpaceMatrix", lightSpaceMatrix);

  }
}

void RenderSystem::RenderMainPass(ECSManager& ecsmanager, Program& program, glm::mat4& view, glm::mat4& projection, glm::mat4x4& model)
{
  program.use();
  RenderScene(ecsmanager, program, model, view, projection);
}

void RenderSystem::RenderDebugQuad(Program& quad_program, unsigned int depthMap)
{
  quad_program.use();
  quad_program.setFloat("near_plane", -25.0f);
  quad_program.setFloat("far_plane", 25.0f);
  glActiveTexture(GL_TEXTURE10);
  glBindTexture(GL_TEXTURE_2D, depthMap);
  quad_program.unuse();
  //renderQuad();
}

void RenderSystem::drawModel(const TransformComponent* transform, const RenderComponent* model, Program& program) {
  if (!model || !model->model) return;
  model->model->Draw(program);
}

void RenderSystem::UpdateTransformMatrix(TransformComponent& transform)
{

  transform.transform_matrix = glm::mat4(1.0f);
  transform.transform_matrix = glm::translate(transform.transform_matrix, transform.position);
  transform.transform_matrix *= glm::mat4_cast(glm::quat(glm::radians(transform.rotation)));
  transform.transform_matrix = glm::scale(transform.transform_matrix, transform.scale);

}


void RenderSystem::drawShape(const TransformComponent* transform, const ShapeComponent* shape) {
  glPushMatrix();

  // Aplicar transformaciones 2D
  glTranslatef(transform->position.x, transform->position.y, transform->position.z);
  glRotatef(transform->rotation.z, 0.0f, 0.0f, 1.0f);  // Solo rotación en Z para 2D
  glScalef(transform->scale.x, transform->scale.y, 1.0f);

  // Dibujar la forma
  glColor4f(shape->color.x, shape->color.y, shape->color.z, shape->color.w);
  glBegin(GL_POLYGON);
  for (const Vec3& vertex : shape->vertices) {
    glVertex3f(vertex.x, vertex.y, vertex.z);
  }
  glEnd();

  glPopMatrix();
}


void AnimationSystem::update(TransformComponent* transform, AnimationComponent* anim, float deltaTime) {
  if (anim->active) {
    // Actualizar tiempo de animación
    anim->elapsedTime += deltaTime;
    if (anim->elapsedTime > anim->duration) {
      anim->elapsedTime = anim->duration; // Detener en el tiempo máximo
      return;
    }

    // Aplicar animación al transform usando glm::vec3
    transform->position = transform->position + (anim->translation * deltaTime);
    transform->rotation = transform->rotation + (anim->rotation * deltaTime);
    transform->scale = transform->scale + (anim->scale * deltaTime);
  }
}
void InputSystem::updateFlyCam(InputComponent* input, CameraComponent* camera, Input& inputManager, float deltaTime) {
  if (!input->active) return;

  input->keyReceived = inputManager.getCurrentlyPressedKey();

  // Procesar movimiento del ratón
  double mouseX, mouseY;
  inputManager.getMousePosition(mouseX, mouseY);

  static double lastX = mouseX;
  static double lastY = mouseY;

  float xOffset = (float)(mouseX - lastX);
  float yOffset = (float)(lastY - mouseY); // Invertido porque Y va de abajo hacia arriba

  lastX = mouseX;
  lastY = mouseY;

  // Actualizar ángulos de la cámara solo si el botón derecho está presionado
  if (inputManager.isMouseButtonPressed(inputManager.MOUSE_BUTTON_RIGHT)) {
    camera->yaw += xOffset * camera->mouseSensitivity;
    camera->pitch += yOffset * camera->mouseSensitivity;

    // Limitar el pitch para evitar que la cámara se voltee
    camera->pitch = glm::clamp(camera->pitch, -89.0f, 89.0f);

    // Actualizar los vectores de la cámara basados en los nuevos ángulos
    //camera->updateCameraVectors();

    // Velocidad base de movimiento
    float currentSpeed = camera->movementSpeed;

    // Ajustar por deltaTime para movimiento consistente
    currentSpeed *= deltaTime;

    // Procesar entrada de teclado para movimiento
    if (input->keyReceived == Input::KEY_W)
      camera->position += camera->front * currentSpeed;
    if (input->keyReceived == Input::KEY_S)
      camera->position -= camera->front * currentSpeed;
    if (input->keyReceived == Input::KEY_A)
      camera->position -= camera->right * currentSpeed;
    if (input->keyReceived == Input::KEY_D)
      camera->position += camera->right * currentSpeed;
    if (input->keyReceived == Input::KEY_E)
      camera->position += camera->up * currentSpeed;
    if (input->keyReceived == Input::KEY_Q)
      camera->position -= camera->up * currentSpeed;
  }
  camera->updateCameraVectors();


  // Actualizar la matriz de vista después del movimiento
  camera->updateViewMatrix();
  camera->updateProjectionMatrix();

}
void InputSystem::updateEntity(InputComponent* input, Input& inputManager, float deltaTime)
{
  if (!input->active) return;

  if (input->processInput != nullptr) {
    input->processInput(input, deltaTime);
  }
}



void ScriptSystem::initialize(ECSManager& ecsManager) {
  std::cout << "ScriptSystem::initialize() started" << std::endl;

  // Primero inicializar el intérprete de Python
  try {
    PythonScript::initPythonInterpreter();

    // Inicializar los bindings de ECS
    py::gil_scoped_acquire acquire;
    initECSPythonBindings(ecsManager);
  }
  catch (const std::exception& e) {
    std::cerr << "Failed to initialize Python interpreter or ECS bindings: " << e.what() << std::endl;
    return;
  }

  // Resto del código existente para cargar scripts
  for (Entity entity = 1; entity < ecsManager.get_nextEntity(); ++entity) {
    if (!ecsManager.isEntityAlive(entity)) {
      continue;
    }

    // Obtener componente de script si existe
    auto scriptComponentOpt = ecsManager.getComponent<ScriptComponent>(entity);
    if (!scriptComponentOpt.has_value()) {
      continue;
    }

    auto& scriptComponent = *scriptComponentOpt.value();
    if (scriptComponent.initialized || scriptComponent.scriptPath.empty()) {
      continue;
    }

    // Cargar el script
    if (loadScript(ecsManager, entity, scriptComponent.scriptPath)) {
      try {
        scriptComponent.script->start(entity);
        scriptComponent.initialized = true;
        scriptComponent.active = true;
      }
      catch (const std::exception& e) {
        std::cerr << "Error calling start() method: " << e.what() << std::endl;
      }
    }
  }

  std::cout << "ScriptSystem::initialize() completed" << std::endl;
}
void ScriptSystem::update(ECSManager& ecsManager, float deltaTime)
{
  // Iterate through all entities
  for (Entity entity = 1; entity < ecsManager.get_nextEntity(); ++entity) {
    if (!ecsManager.isEntityAlive(entity)) {
      continue;
    }

    // Get the script component if it exists
    auto scriptComponentOpt = ecsManager.getComponent<ScriptComponent>(entity);
    if (!scriptComponentOpt.has_value()) {
      continue;
    }

    auto& scriptComponent = *scriptComponentOpt.value();

    // Skip if not initialized, inactive, or no script is loaded
    if (!scriptComponent.initialized || !scriptComponent.active || !scriptComponent.script) {
      continue;
    }

    // Check for hot reload if enabled
    if (scriptComponent.enableHotReload) {
      scriptComponent.timeSinceLastCheck += deltaTime;

      if (scriptComponent.timeSinceLastCheck >= scriptComponent.hotReloadCheckInterval) {
        try {
          if (scriptComponent.script->checkAndReload()) {
            // If script was reloaded, reinitialize it
            scriptComponent.script->start(entity);
          }
        }
        catch (const std::exception& e) {
          std::cerr << "Error during hot reload: " << e.what() << std::endl;
        }
        scriptComponent.timeSinceLastCheck = 0.0f;
      }
    }

    // Call the update method on the script
    try {
      scriptComponent.script->update(entity, deltaTime);
    }
    catch (const std::exception& e) {
      std::cerr << "Error updating script for entity " << entity << ": " << e.what() << std::endl;
    }
  }
}

bool ScriptSystem::loadScript(ECSManager& ecsManager, Entity entity, const std::string& scriptPath)
{
  auto scriptComponentOpt = ecsManager.getComponent<ScriptComponent>(entity);
  if (!scriptComponentOpt.has_value()) {
    std::cerr << "Entity " << entity << " has no ScriptComponent" << std::endl;
    return false;
  }

  auto& scriptComponent = *scriptComponentOpt.value();

  try {
    // Create a new Python script instance
    auto pythonScript = std::make_shared<PythonScript>(scriptPath);

    // Store the script in the component
    scriptComponent.script = pythonScript;
    scriptComponent.scriptPath = scriptPath;

    std::cout << "Successfully loaded script: " << scriptPath << " for entity: " << entity << std::endl;
    return true;
  }
  catch (const std::exception& e) {
    std::cerr << "Failed to load script: " << scriptPath << " for entity: " << entity << std::endl;
    std::cerr << "Error: " << e.what() << std::endl;
    return false;
  }
}

void ScriptSystem::shutdown()
{
  // Finaliza el intérprete de Python
  try {
    PythonScript::finalizePythonInterpreter();
    std::cout << "Script system shutdown successfully" << std::endl;
  }
  catch (const std::exception& e) {
    std::cerr << "Error during script system shutdown: " << e.what() << std::endl;
  }
}

namespace py = pybind11;

// Función para inicializar los bindings de ECS
void ScriptSystem::initECSPythonBindings(ECSManager& ecsManager) {
  // Crear un módulo Python para nuestras funciones de ECS
  py::module_ ecs = py::module_::module_("luqui_ecs");

  // ----- Funciones para TransformComponent -----

  // Obtener posición
  ecs.def("get_position", [&ecsManager](Entity entity) -> py::tuple {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return py::make_tuple(0.0f, 0.0f, 0.0f);
    }
    auto& transform = *transformOpt.value();
    return py::make_tuple(transform.position.x, transform.position.y, transform.position.z);
    });

  // Establecer posición
  ecs.def("set_position", [&ecsManager](Entity entity, float x, float y, float z) -> bool {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return false;
    }

    auto& transform = *transformOpt.value();
    transform.position = glm::vec3(x, y, z);
    RenderSystem::UpdateTransformMatrix(transform);
    return true;
    });

  // Obtener rotación
  ecs.def("get_rotation", [&ecsManager](Entity entity) -> py::tuple {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return py::make_tuple(0.0f, 0.0f, 0.0f);
    }
    auto& transform = *transformOpt.value();
    return py::make_tuple(transform.rotation.x, transform.rotation.y, transform.rotation.z);
    });

  // Establecer rotación
  ecs.def("set_rotation", [&ecsManager](Entity entity, float x, float y, float z) -> bool {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return false;
    }

    auto& transform = *transformOpt.value();
    transform.rotation = glm::vec3(x, y, z);
    RenderSystem::UpdateTransformMatrix(transform);
    return true;
    });

  // Añadir incremento a la rotación
  ecs.def("add_rotation", [&ecsManager](Entity entity, float x, float y, float z) -> bool {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return false;
    }

    auto& transform = *transformOpt.value();
    transform.rotation.x += x;
    transform.rotation.y += y;
    transform.rotation.z += z;
    RenderSystem::UpdateTransformMatrix(transform);
    return true;
    });

  // Obtener escala
  ecs.def("get_scale", [&ecsManager](Entity entity) -> py::tuple {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return py::make_tuple(1.0f, 1.0f, 1.0f);
    }
    auto& transform = *transformOpt.value();
    return py::make_tuple(transform.scale.x, transform.scale.y, transform.scale.z);
    });

  // Establecer escala
  ecs.def("set_scale", [&ecsManager](Entity entity, float x, float y, float z) -> bool {
    auto transformOpt = ecsManager.getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      return false;
    }

    auto& transform = *transformOpt.value();
    transform.scale = glm::vec3(x, y, z);
    RenderSystem::UpdateTransformMatrix(transform);
    return true;
    });

  // Registrar el módulo en sys.modules para hacerlo accesible desde los scripts
  py::module_::import("sys").attr("modules")["luqui_ecs"] = ecs;

  std::cout << "ECS Python bindings initialized successfully" << std::endl;
}
