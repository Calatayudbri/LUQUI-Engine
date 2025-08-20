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
#include "DeferredRenderer.hpp" // Nuevo include
#include "SkyBox.hpp"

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
        }
        }();

    auto const severity_str = [severity]() {
        switch (severity) {
        case GL_DEBUG_SEVERITY_NOTIFICATION: return "NOTIFICATION";
        case GL_DEBUG_SEVERITY_LOW: return "LOW";
        case GL_DEBUG_SEVERITY_MEDIUM: return "MEDIUM";
        case GL_DEBUG_SEVERITY_HIGH: return "HIGH";
        }
        }();
    std::cout << src_str << ", " << type_str << ", " << severity_str << ", " << id << ": " << message << '\n';
}

int main() {
    auto WS = WindowSystem::make();
    auto window = Window::make(LUQUI_Window_Width, LUQUI_Window_Height, "LUQUI");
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

    Shader SkyBoxFragment(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/SkyBoxFragment.fs");
    Shader SkyBoxVertex(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/SkyBoxVertex.vs");
    Program SkyBoxProgram(&SkyBoxVertex, &SkyBoxFragment);

    DeferredRenderer deferredRenderer(LUQUI_Window_Width, LUQUI_Window_Height);
    ///////END OF PROGRAM & SHADERS/////

    // Creamos un gestor de entidades
    ECSManager ecsmanager;

    // Declaramos los sistemas que se utilizarán en el programa.
    RenderSystem renderSystem;
    InputSystem inputSystem;

    //Create Skybox
    std::vector<std::string> faces{
    "../data/SkyBox/px.png",
    "../data/SkyBox/nx.png",
    "../data/SkyBox/py.png",
    "../data/SkyBox/ny.png",
    "../data/SkyBox/pz.png",
    "../data/SkyBox/nz.png"
    };

    Skybox skybox(faces);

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
        camera.position = glm::vec3(0.0f, 0.0f, 0.0f);
        camera.updateCameraVectors(); // Actualizar vectores de cámara
        camera.updateViewMatrix(); // Actualizar la matriz de vista
        camera.updateProjectionMatrix(); // Actualizar matriz de proyección
        });

    ecsmanager.addComponent<InputComponent>(CameraEntity);
    ecsmanager.editComponent<InputComponent>(CameraEntity, [](InputComponent& input) {
        input.active = true;
        input.followingMouse = true;
        });

    ecsmanager.addComponent<TransformComponent>(CameraEntity);
    ecsmanager.editComponent<TransformComponent>(CameraEntity, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = { -200.0f, 130.0f, 40.0f };
        tr.rotation = { 0.0f, 0.0f, 0.0f };
        tr.scale = { 1.0f, 1.0f, 1.0f };
        });

    ecsmanager.editComponent<NameComponent>(CameraEntity, [](NameComponent& cameraName) {
        cameraName.active = true;
        cameraName.name = "Camera";
        });

    Entity lightEntity = ecsmanager.createEntity();

    ecsmanager.editComponent<LightComponent>(lightEntity, [](LightComponent& light) {
        light.type = LightType::Point; // Tipo de luz (Spotlight)
        light.color = glm::vec3(1.0f, 1.0f, 1.0f); // Color de la luz (blanco)
        light.direction = glm::vec3(0.0f, -1.0f, 0.0f); // Dirección de la luz
        light.intensity = 2.0f; // Intensidad de la luz
        light.farPlane = 25.0f;
        light.nearPlane = -25.0f;
        light.cutoff = glm::cos(glm::radians(12.5f)); // Ángulo de corte interior (12.5 grados)
        light.outerCutoff = glm::cos(glm::radians(17.5f)); // Ángulo de corte exterior (17.5 grados)
        light.radius = 15.0f;
        });

    ecsmanager.editComponent<TransformComponent>(lightEntity, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(8.0f, 1.0f, 0.0f);
        });

    Entity spotlightEntity = ecsmanager.createEntity();

    ecsmanager.editComponent<LightComponent>(spotlightEntity, [](LightComponent& light) {
        light.type = LightType::Spot; // Tipo de luz (Spotlight)
        light.color = glm::vec3(1.0f, 1.0f, 1.0f); // Color de la luz (blanco)
        light.direction = glm::vec3(0.0f, -1.0f, 0.0f); // Dirección de la luz
        light.intensity = 2.0f; // Intensidad de la luz
        light.farPlane = 25.0f;
        light.nearPlane = 1.0f;
        light.cutoff = glm::cos(glm::radians(12.5f)); // Ángulo de corte interior (12.5 grados)
        light.outerCutoff = glm::cos(glm::radians(17.5f)); // Ángulo de corte exterior (17.5 grados)
        light.radius = 25.0f;
        });

    ecsmanager.editComponent<TransformComponent>(spotlightEntity, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(0.0f, 10.0f, 0.0f);
        });

    //
    //    Entity DirectionallightEntity = ecsmanager.createEntity();
    //
    //ecsmanager.editComponent<LightComponent>(DirectionallightEntity, [](LightComponent& light) {
    //	light.type = LightType::Directional; // Tipo de luz (Spotlight)
    //	light.color = glm::vec3(1.0f, 1.0f, 1.0f); // Color de la luz (blanco)
    //	light.position = glm::vec3(0.0f, 10.0f, 0.0f); // Posición de la luz
    //	light.direction = glm::vec3(0.0f, -1.0f, 0.0f); // Dirección de la luz
    //	light.intensity = 2.0f; // Intensidad de la luz
    //	light.farPlane = 25.0f;
    //	light.nearPlane = -25.0f;
    //	light.cutoff = glm::cos(glm::radians(12.5f)); // Ángulo de corte interior (12.5 grados)
    //	light.outerCutoff = glm::cos(glm::radians(17.5f)); // Ángulo de corte exterior (17.5 grados)
    //	light.radius = 25.0f;
    //	});

        // Cargar modelo de cubo
    auto mesh = std::make_shared<Model>("../data/Models/Alduin/Alduin.obj", "dragon");
    auto cube_mesh = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
    ecsmanager.resources.push_back(mesh);
    ecsmanager.resources.push_back(cube_mesh);
    // Crear la primera entidad para el modelo
    Entity modelEntity1 = ecsmanager.createEntity();

    ecsmanager.editComponent<TransformComponent>(modelEntity1, [](TransformComponent& transform) {
        transform.position = { 0.0f, 0.0f, 0.0f }; // Posición del primer modelo
        transform.scale = { 0.01f, 0.01f, 0.01f };
        });

    ecsmanager.editComponent<RenderComponent>(modelEntity1, [&](RenderComponent& modelComp) {
        modelComp.model = mesh; // Cargar el primer modelo
        });

    ecsmanager.addComponent<NameComponent>(modelEntity1);
    ecsmanager.editComponent<NameComponent>(modelEntity1, [](NameComponent& modelName) {
        modelName.active = true;
        modelName.name = "Cube Model";
        });
    
    Entity cubeEntity1 = ecsmanager.createEntity();
    Entity cubeEntity2 = ecsmanager.createEntity();
    Entity cubeEntity3 = ecsmanager.createEntity();
    Entity cubeEntity4 = ecsmanager.createEntity();
    ecsmanager.editComponent<TransformComponent>(cubeEntity1, [](TransformComponent& transform) {
        transform.position = { 0.0f, 1.5f, 0.0f }; // Posición del primer modelo
        transform.scale = { 0.5f, 0.5f, 0.5f };
        });

    ecsmanager.editComponent<RenderComponent>(cubeEntity1, [&](RenderComponent& modelComp) {
        modelComp.model = cube_mesh; // Cargar el primer modelo
        });

    ecsmanager.editComponent<TransformComponent>(cubeEntity2, [](TransformComponent& transform) {
        transform.position = { 2.0f, 0.0f, 1.0f }; // Posición del primer modelo
        transform.scale = { 0.5f, 0.5f, 0.5f };
        });

    ecsmanager.editComponent<RenderComponent>(cubeEntity2, [&](RenderComponent& modelComp) {
        modelComp.model = cube_mesh; // Cargar el primer modelo
        });

    ecsmanager.editComponent<TransformComponent>(cubeEntity3, [](TransformComponent& transform) {
        transform.position = { -1.0f,0.0f,2.0f }; // Posición del primer modelo
        transform.scale = { 0.25f, 0.25f, 0.25f };
        transform.rotation = { 60.0f,0.0f,60.0f };
        });

    ecsmanager.editComponent<RenderComponent>(cubeEntity3, [&](RenderComponent& modelComp) {
        modelComp.model = cube_mesh; // Cargar el primer modelo
        });


    ecsmanager.editComponent<TransformComponent>(cubeEntity4, [](TransformComponent& transform) {
        transform.position = { 0.0f,-2.0f, 0.0f }; // Posición del primer modelo
        transform.scale = { 10.0f, 1.0f, 10.0f };
        });

    ecsmanager.editComponent<RenderComponent>(cubeEntity4, [&](RenderComponent& modelComp) {
        modelComp.model = cube_mesh; // Cargar el primer modelo
        });
        

    // Inicializar ImGui
    LuquiImgui imgui(&window.value());

    // Variables para el deltaTime
    float deltaTime = 0.0f;
    float lastFrameTime = 0.0f;

    // Ciclo del juego
    while (!window->isOpen()) {
        // Calcular deltaTime
        float currentTime = (float)glfwGetTime();
        deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;

        imgui.NewFrame();

        float rotation = glm::radians(currentTime * 100.0f);

        // Actualizar transformaciones
        for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
            if (!ecsmanager.isEntityAlive(entity)) continue;

            auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
            if (transformOpt && transformOpt.value()->active) {
                transformOpt.value()->rotation.y = rotation;
                RenderSystem::UpdateTransformMatrix(*transformOpt.value());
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

            // Actualizar matrices de cámara
            cameraComponent.value()->updateViewMatrix();
            cameraComponent.value()->updateProjectionMatrix();
            view = cameraComponent.value()->view;
            projection = cameraComponent.value()->projection;
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        

        deferredRenderer.GeometryPass(ecsmanager, gBufferProgram, view, projection);
        
        deferredRenderer.ShadowPass(ecsmanager, shadowProgram, pointShadowProgram, lightingProgram, CameraEntity);
        glViewport(0, 0, LUQUI_Window_Width, LUQUI_Window_Height);
        deferredRenderer.LightingPass(ecsmanager, lightingProgram, CameraEntity);
        deferredRenderer.FinalPass(lightingProgram);
        deferredRenderer.SkyBoxPass(skybox,SkyBoxProgram,view,projection);

        imgui.EntityWindows(ecsmanager);
        imgui.Render();
        window->render();
    }
    window->~Window();
    WS->~WindowSystem();
    return 0;
}