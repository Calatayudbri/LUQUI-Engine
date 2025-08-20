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
#include "DeferredRenderer.hpp"

// Callback para mensajes de depuración de OpenGL
void message_callback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, GLchar const* message, void const* user_param) {
    auto const src_str = [source]() {
        switch (source) {
        case GL_DEBUG_SOURCE_API: return "API";
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "WINDOW SYSTEM";
        case GL_DEBUG_SOURCE_SHADER_COMPILER: return "SHADER COMPILER";
        case GL_DEBUG_SOURCE_THIRD_PARTY: return "THIRD PARTY";
        case GL_DEBUG_SOURCE_APPLICATION: return "APPLICATION";
        case GL_DEBUG_SOURCE_OTHER: return "OTHER";
        default: return "OTHER";
        }
        }();

    auto const type_str = [type]() {
        switch (type) {
        case GL_DEBUG_TYPE_ERROR: return "ERROR";
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "DEPRECATED_BEHAVIOR";
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: return "UNDEFINED_BEHAVIOR";
        case GL_DEBUG_TYPE_PORTABILITY: return "PORTABILITY";
        case GL_DEBUG_TYPE_PERFORMANCE: return "PERFORMANCE";
        case GL_DEBUG_TYPE_MARKER: return "MARKER";
        case GL_DEBUG_TYPE_OTHER: return "OTHER";
        default: return "OTHER";
        }
        }();

    auto const severity_str = [severity]() {
        switch (severity) {
        case GL_DEBUG_SEVERITY_NOTIFICATION: return "NOTIFICATION";
        case GL_DEBUG_SEVERITY_LOW: return "LOW";
        case GL_DEBUG_SEVERITY_MEDIUM: return "MEDIUM";
        case GL_DEBUG_SEVERITY_HIGH: return "HIGH";
        default: return "OTHER";
        }
        }();
    std::cout << src_str << ", " << type_str << ", " << severity_str << ", " << id << ": " << message << '\n';
}

// Estructura para almacenar información de movimiento
struct MovementInfo {
    Entity entity;
    glm::vec3 basePosition;
    glm::vec3 rotationSpeed;
    glm::vec3 orbitCenter;
    float orbitRadius;
    float orbitSpeed;
    bool isOrbiting;
    bool isRotating;
    float bobbingAmplitude;
    float bobbingSpeed;
    bool isBobbing;
};

int main() {
    auto WS = WindowSystem::make();
    auto window = Window::make(LUQUI_Window_Width, LUQUI_Window_Height, "LUQUI - Enhanced Deferred Rendering Demo");
    if (nullptr == window->window) {
        return -1;
    }
    srand((unsigned int)time(NULL));
    window->setCurrentWindowActive();

    // Inicializar GLEW
    GLenum err = glewInit();
    if (GLEW_OK != err) {
        std::cerr << "Error: " << glewGetErrorString(err) << std::endl;
        return -2;
    }

    // Configurar depuración de OpenGL
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(message_callback, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);

    // Declaramos un gestor de input asociado a la ventana en activo.
    Input input(window->window);

    ///////START OF PROGRAM & SHADERS/////
    Shader shadowVertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/shadow_vertex.vs");
    Shader shadowFragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/shadow_fragment.fs");
    Program shadowProgram(&shadowVertex, &shadowFragment);

    Shader pointShadowVertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/point_shadow_vertex.vs");
    Shader pointShadowGeometry(Shader::ShaderType::kShaderType_Geometry, "../data/Shaders/point_shadow_geometry.gs");
    Shader pointShadowFragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/point_shadow_fragment.fs");
    Program pointShadowProgram(&pointShadowVertex, &pointShadowGeometry, &pointShadowFragment);

    Shader lightingVertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/Lighting_deferred.vs");
    Shader lightingFragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/Lighting_deferred.fs");
    Program lightingProgram(&lightingVertex, &lightingFragment);

    Shader geometryVertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/g_buffer.vs");
    Shader geometryFragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/g_buffer.fs");
    Program gBufferProgram(&geometryVertex, &geometryFragment);

    DeferredRenderer deferredRenderer(LUQUI_Window_Width, LUQUI_Window_Height);
    ///////END OF PROGRAM & SHADERS/////

    // Creamos un gestor de entidades
    ECSManager ecsmanager;

    // Declaramos los sistemas que se utilizarán en el programa.
    RenderSystem renderSystem;
    InputSystem inputSystem;

    // Crear listas de componentes
    ecsmanager.addComponentType<TransformComponent>();
    ecsmanager.addComponentType<InputComponent>();
    ecsmanager.addComponentType<RenderComponent>();
    ecsmanager.addComponentType<LightComponent>();
    ecsmanager.addComponentType<CameraComponent>();
    ecsmanager.addComponentType<NameComponent>();

    //Camera Entity
    Entity CameraEntity = ecsmanager.createEntity();
    ecsmanager.addComponent<CameraComponent>(CameraEntity);
    ecsmanager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
        camera.active = true;
        camera.position = glm::vec3(-15.0f, 8.0f, 15.0f); 
        camera.updateCameraVectors();
        camera.updateViewMatrix();
        camera.updateProjectionMatrix();
        });

    ecsmanager.addComponent<InputComponent>(CameraEntity);
    ecsmanager.editComponent<InputComponent>(CameraEntity, [](InputComponent& input) {
        input.active = true;
        input.followingMouse = true;
        });

    ecsmanager.addComponent<TransformComponent>(CameraEntity);
    ecsmanager.editComponent<TransformComponent>(CameraEntity, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = { -15.0f, 8.0f, 15.0f };
        tr.rotation = { 0.0f, 0.0f, 0.0f };
        tr.scale = { 1.0f, 1.0f, 1.0f };
        });

    ecsmanager.editComponent<NameComponent>(CameraEntity, [](NameComponent& cameraName) {
        cameraName.active = true;
        cameraName.name = "Main Camera";
        });

    // Crear múltiples luces con diferentes colores y tipos
    Entity pointLight1 = ecsmanager.createEntity();
    ecsmanager.editComponent<LightComponent>(pointLight1, [](LightComponent& light) {
        light.type = LightType::Point;
        light.color = glm::vec3(1.0f, 0.2f, 0.2f); // Luz roja
        light.intensity = 2.0f;
        light.farPlane = 25.0f;
        light.nearPlane = -25.0f;
        light.radius = 15.0f;
        });
    ecsmanager.editComponent<TransformComponent>(pointLight1, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(8.0f, 3.0f, 0.0f);
        });
    ecsmanager.editComponent<NameComponent>(pointLight1, [](NameComponent& name) {
        name.name = "Red Point Light";
        });

    Entity pointLight2 = ecsmanager.createEntity();
    ecsmanager.editComponent<LightComponent>(pointLight2, [](LightComponent& light) {
        light.type = LightType::Point;
        light.color = glm::vec3(0.2f, 1.0f, 0.2f); // Luz verde
        light.intensity = 2.0f;
        light.farPlane = 25.0f;
        light.nearPlane = -25.0f;
        light.radius = 15.0f;
        });
    ecsmanager.editComponent<TransformComponent>(pointLight2, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(-8.0f, 3.0f, 0.0f);
        });
    ecsmanager.editComponent<NameComponent>(pointLight2, [](NameComponent& name) {
        name.name = "Green Point Light";
        });

    Entity spotLight = ecsmanager.createEntity();
    ecsmanager.editComponent<LightComponent>(spotLight, [](LightComponent& light) {
        light.type = LightType::Spot;
        light.color = glm::vec3(1.0f, 1.0f, 1.0f); // Luz azul
        light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
        light.intensity = 1.0f;
        light.farPlane = 25.0f;
        light.nearPlane = 1.0f;
        light.cutoff = glm::cos(glm::radians(60.0f));
        light.outerCutoff = glm::cos(glm::radians(0.0f));
        light.radius = 20.0f;
        });
    ecsmanager.editComponent<TransformComponent>(spotLight, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(0.0f, 12.0f, 0.0f);
        });
    ecsmanager.editComponent<NameComponent>(spotLight, [](NameComponent& name) {
        name.name = "White Spot Light";
        });

    // Cargar modelos
    auto mesh = std::make_shared<Model>("../data/Models/Alduin/Alduin.obj", "dragon");
    auto cube_mesh = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
    ecsmanager.resources.push_back(mesh);
    ecsmanager.resources.push_back(cube_mesh);

    // Crear el modelo principal (dragón)
    Entity mainDragon = ecsmanager.createEntity();
    ecsmanager.editComponent<TransformComponent>(mainDragon, [](TransformComponent& transform) {
        transform.position = { 0.0f, 2.0f, 0.0f };
        transform.scale = { 0.015f, 0.015f, 0.015f };
        });
    ecsmanager.editComponent<RenderComponent>(mainDragon, [&](RenderComponent& modelComp) {
        modelComp.model = mesh;
        });
    ecsmanager.editComponent<NameComponent>(mainDragon, [](NameComponent& modelName) {
        modelName.name = "Main Dragon";
        });

    // Crear el suelo
    Entity floor = ecsmanager.createEntity();
    ecsmanager.editComponent<TransformComponent>(floor, [](TransformComponent& transform) {
        transform.position = { 0.0f, -2.0f, 0.0f };
        transform.scale = { 20.0f, 0.5f, 20.0f };
        });
    ecsmanager.editComponent<RenderComponent>(floor, [&](RenderComponent& modelComp) {
        modelComp.model = cube_mesh;
        });
    ecsmanager.editComponent<NameComponent>(floor, [](NameComponent& name) {
        name.name = "Floor";
        });

    // Crear cubos orbitantes
    std::vector<MovementInfo> movingEntities;
    
    // Crear anillo de cubos orbitantes
    const int numOrbitingCubes = 8;
    const float orbitRadius = 6.0f;
    for (int i = 0; i < numOrbitingCubes; i++) {
        Entity orbitingCube = ecsmanager.createEntity();
        
        float angle = (2.0f * M_PI * i) / numOrbitingCubes;
        glm::vec3 initialPos = glm::vec3(
            cos(angle) * orbitRadius, 
            1.0f, 
            sin(angle) * orbitRadius
        );
        
        ecsmanager.editComponent<TransformComponent>(orbitingCube, [initialPos](TransformComponent& transform) {
            transform.position = initialPos;
            transform.scale = { 0.3f, 0.3f, 0.3f };
            transform.rotation = { 0.0f, 0.0f, 0.0f };
            });
        
        ecsmanager.editComponent<RenderComponent>(orbitingCube, [&](RenderComponent& modelComp) {
            modelComp.model = cube_mesh;
            });
        
        ecsmanager.editComponent<NameComponent>(orbitingCube, [i](NameComponent& name) {
            name.name = "Orbiting Cube " + std::to_string(i + 1);
            });

        // Agregar información de movimiento
        MovementInfo moveInfo;
        moveInfo.entity = orbitingCube;
        moveInfo.basePosition = initialPos;
        moveInfo.orbitCenter = glm::vec3(0.0f, 1.0f, 0.0f);
        moveInfo.orbitRadius = orbitRadius;
        moveInfo.orbitSpeed = 0.5f + (i * 0.1f); // Velocidades ligeramente diferentes
        moveInfo.isOrbiting = true;
        moveInfo.isRotating = true;
        moveInfo.rotationSpeed = glm::vec3(45.0f, 90.0f, 30.0f); // grados por segundo
        moveInfo.isBobbing = false;
        movingEntities.push_back(moveInfo);
    }

    // Crear torres de cubos con movimiento vertical
    const int numTowers = 4;
    const float towerDistance = 12.0f;
    for (int i = 0; i < numTowers; i++) {
        float angle = (2.0f * M_PI * i) / numTowers;
        glm::vec3 towerBase = glm::vec3(
            cos(angle) * towerDistance,
            0.0f,
            sin(angle) * towerDistance
        );

        // Crear 3 cubos por torre
        for (int j = 0; j < 3; j++) {
            Entity towerCube = ecsmanager.createEntity();
            
            glm::vec3 cubePos = towerBase + glm::vec3(0.0f, j * 1.5f, 0.0f);
            
            ecsmanager.editComponent<TransformComponent>(towerCube, [cubePos](TransformComponent& transform) {
                transform.position = cubePos;
                transform.scale = { 0.4f, 0.4f, 0.4f };
                });
            
            ecsmanager.editComponent<RenderComponent>(towerCube, [&](RenderComponent& modelComp) {
                modelComp.model = cube_mesh;
                });
            
            ecsmanager.editComponent<NameComponent>(towerCube, [i, j](NameComponent& name) {
                name.name = "Tower " + std::to_string(i + 1) + " Cube " + std::to_string(j + 1);
                });

            // Solo los cubos superiores tienen movimiento de bobbing
            if (j > 0) {
                MovementInfo moveInfo;
                moveInfo.entity = towerCube;
                moveInfo.basePosition = cubePos;
                moveInfo.isOrbiting = false;
                moveInfo.isRotating = true;
                moveInfo.rotationSpeed = glm::vec3(20.0f, 45.0f, 0.0f);
                moveInfo.isBobbing = true;
                moveInfo.bobbingAmplitude = 0.5f + (j * 0.3f);
                moveInfo.bobbingSpeed = 1.0f + (i * 0.2f);
                movingEntities.push_back(moveInfo);
            }
        }
    }

    // Crear cubos flotantes con movimiento aleatorio
    const int numFloatingCubes = 6;
    for (int i = 0; i < numFloatingCubes; i++) {
        Entity floatingCube = ecsmanager.createEntity();
        
        // Posiciones aleatorias
        glm::vec3 randomPos = glm::vec3(
            (rand() % 16) - 8.0f,
            4.0f + (rand() % 4),
            (rand() % 16) - 8.0f
        );
        
        ecsmanager.editComponent<TransformComponent>(floatingCube, [randomPos](TransformComponent& transform) {
            transform.position = randomPos;
            transform.scale = { 0.25f, 0.25f, 0.25f };
            });
        
        ecsmanager.editComponent<RenderComponent>(floatingCube, [&](RenderComponent& modelComp) {
            modelComp.model = cube_mesh;
            });
        
        ecsmanager.editComponent<NameComponent>(floatingCube, [i](NameComponent& name) {
            name.name = "Floating Cube " + std::to_string(i + 1);
            });

        MovementInfo moveInfo;
        moveInfo.entity = floatingCube;
        moveInfo.basePosition = randomPos;
        moveInfo.isOrbiting = false;
        moveInfo.isRotating = true;
        moveInfo.rotationSpeed = glm::vec3(
            (rand() % 90) + 10.0f,
            (rand() % 90) + 10.0f,
            (rand() % 90) + 10.0f
        );
        moveInfo.isBobbing = true;
        moveInfo.bobbingAmplitude = 0.3f + ((rand() % 100) / 100.0f);
        moveInfo.bobbingSpeed = 0.8f + ((rand() % 100) / 100.0f);
        movingEntities.push_back(moveInfo);
    }

    // Información de movimiento para las luces
    MovementInfo lightMove1, lightMove2;
    
    lightMove1.entity = pointLight1;
    lightMove1.basePosition = glm::vec3(8.0f, 3.0f, 0.0f);
    lightMove1.orbitCenter = glm::vec3(0.0f, 3.0f, 0.0f);
    lightMove1.orbitRadius = 8.0f;
    lightMove1.orbitSpeed = 0.3f;
    lightMove1.isOrbiting = true;
    lightMove1.isRotating = false;
    lightMove1.isBobbing = false;
    
    lightMove2.entity = pointLight2;
    lightMove2.basePosition = glm::vec3(-8.0f, 3.0f, 0.0f);
    lightMove2.orbitCenter = glm::vec3(0.0f, 3.0f, 0.0f);
    lightMove2.orbitRadius = 8.0f;
    lightMove2.orbitSpeed = -0.3f; // Orbita en dirección opuesta
    lightMove2.isOrbiting = true;
    lightMove2.isRotating = false;
    lightMove2.isBobbing = false;
    
    movingEntities.push_back(lightMove1);
    movingEntities.push_back(lightMove2);

    // Inicializar ImGui
    LuquiImgui imgui(&window.value());

    // Variables para el deltaTime
    float deltaTime = 0.0f;
    float lastFrameTime = 0.0f;
    float totalTime = 0.0f;

    // Ciclo del juego
    while (!window->isOpen()) {
        // Calcular deltaTime
        float currentTime = (float)glfwGetTime();
        deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;
        totalTime += deltaTime;

        imgui.NewFrame();

        // Actualizar entidades con movimiento
        for (auto& moveInfo : movingEntities) {
            auto transformOpt = ecsmanager.getComponent<TransformComponent>(moveInfo.entity);
            if (!transformOpt || !transformOpt.value()->active) continue;

            auto& transform = *transformOpt.value();

            // Movimiento orbital
            if (moveInfo.isOrbiting) {
                float angle = totalTime * moveInfo.orbitSpeed;
                transform.position.x = moveInfo.orbitCenter.x + cos(angle) * moveInfo.orbitRadius;
                transform.position.z = moveInfo.orbitCenter.z + sin(angle) * moveInfo.orbitRadius;
                transform.position.y = moveInfo.orbitCenter.y;
            }

            // Movimiento de bobbing (vertical)
            if (moveInfo.isBobbing) {
                float bobOffset = sin(totalTime * moveInfo.bobbingSpeed) * moveInfo.bobbingAmplitude;
                if (moveInfo.isOrbiting) {
                    transform.position.y = moveInfo.orbitCenter.y + bobOffset;
                } else {
                    transform.position.y = moveInfo.basePosition.y + bobOffset;
                }
            }

            // Rotación continua
            if (moveInfo.isRotating) {
                transform.rotation.x += moveInfo.rotationSpeed.x * deltaTime;
                transform.rotation.y += moveInfo.rotationSpeed.y * deltaTime;
                transform.rotation.z += moveInfo.rotationSpeed.z * deltaTime;
                
                // Mantener ángulos en rango [0, 360]
                if (transform.rotation.x > 360.0f) transform.rotation.x -= 360.0f;
                if (transform.rotation.y > 360.0f) transform.rotation.y -= 360.0f;
                if (transform.rotation.z > 360.0f) transform.rotation.z -= 360.0f;
            }

            RenderSystem::UpdateTransformMatrix(transform);
        }

        // Rotar el dragón principal
        auto dragonTransform = ecsmanager.getComponent<TransformComponent>(mainDragon);
        if (dragonTransform && dragonTransform.value()->active) {
            dragonTransform.value()->rotation.y = totalTime * 30.0f; // 30 grados por segundo
            RenderSystem::UpdateTransformMatrix(*dragonTransform.value());
        }

        // Actualizar todas las demás entidades que no están en la lista de movimiento
        for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
            if (!ecsmanager.isEntityAlive(entity)) continue;

            // Verificar si esta entidad ya está en la lista de movimiento
            bool isMovingEntity = false;
            for (const auto& moveInfo : movingEntities) {
                if (moveInfo.entity == entity) {
                    isMovingEntity = true;
                    break;
                }
            }
            
            // Solo actualizar entidades estáticas o el dragón principal
            if (!isMovingEntity) {
                auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
                if (transformOpt && transformOpt.value()->active) {
                    RenderSystem::UpdateTransformMatrix(*transformOpt.value());
                }
            }
        }

        // Matrices base
        glm::mat4 view = glm::mat4(1.0f);
        glm::mat4 projection = glm::mat4(1.0f);

        // Actualizar cámara
        auto cameraComponent = ecsmanager.getComponent<CameraComponent>(CameraEntity);
        auto inputComp = ecsmanager.getComponent<InputComponent>(CameraEntity);

        if (cameraComponent && cameraComponent.value()->active) {
            if (inputComp && inputComp.value()->active) {
                inputSystem.updateFlyCam(inputComp.value(), cameraComponent.value(), input, deltaTime);
            }

            cameraComponent.value()->updateViewMatrix();
            cameraComponent.value()->updateProjectionMatrix();
            view = cameraComponent.value()->view;
            projection = cameraComponent.value()->projection;
        }

        // Renderizado usando deferred rendering
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Geometry Pass
        deferredRenderer.GeometryPass(ecsmanager, gBufferProgram, view, projection); 

        // Shadow Pass
        deferredRenderer.ShadowPass(ecsmanager, shadowProgram, pointShadowProgram, lightingProgram, CameraEntity);
        
        // Lighting Pass
        glViewport(0, 0, LUQUI_Window_Width, LUQUI_Window_Height);
        deferredRenderer.LightingPass(ecsmanager, lightingProgram, CameraEntity);
   
        // UI
        imgui.EntityWindows(ecsmanager);
        
        // Final Pass
        deferredRenderer.FinalPass(lightingProgram);
        
        imgui.Render();
        window->render();
    }

    return 0;
}