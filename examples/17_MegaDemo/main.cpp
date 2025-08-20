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
    auto window = Window::make(LUQUI_Window_Width, LUQUI_Window_Height, "LUQUI - Controllable Model Demo");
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
    ScriptSystem scriptSystem;

    // Inicializar el sistema de scripts
    scriptSystem.initialize(ecsmanager);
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
    ecsmanager.addComponentType<ScriptComponent>();

    //Camera Entity
    Entity CameraEntity = ecsmanager.createEntity();
    ecsmanager.addComponent<CameraComponent>(CameraEntity);
    ecsmanager.editComponent<CameraComponent>(CameraEntity, [](CameraComponent& camera) {
        camera.active = true;
        camera.position = glm::vec3(0.0f, 5.0f, 10.0f); // Posición inicial de la cámara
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
        tr.position = { 0.0f, 5.0f, 10.0f };
        tr.rotation = { 0.0f, 0.0f, 0.0f };
        tr.scale = { 1.0f, 1.0f, 1.0f };
        });

    ecsmanager.editComponent<NameComponent>(CameraEntity, [](NameComponent& cameraName) {
        cameraName.active = true;
        cameraName.name = "Camera";
        });

    // Crear una luz para iluminar la escena
    Entity lightEntity = ecsmanager.createEntity();
    ecsmanager.addComponent<LightComponent>(lightEntity);
    ecsmanager.editComponent<LightComponent>(lightEntity, [](LightComponent& light) {
        light.type = LightType::Directional;
        light.color = glm::vec3(1.0f, 1.0f, 1.0f); 
        light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
        light.intensity = 0.4f;
        light.farPlane = 25.0f;
        light.nearPlane = -25.0f;
        light.cutoff = 100.0f * glm::cos(glm::radians(0.0f));
        light.outerCutoff = 120.0f * glm::cos(glm::radians(0.0f));
        light.radius = 100.0f;
        });

    ecsmanager.addComponent<TransformComponent>(lightEntity);
    ecsmanager.editComponent<TransformComponent>(lightEntity, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(0.0f, 20.0f, 0.0f);
        });

    ecsmanager.editComponent<NameComponent>(lightEntity, [](NameComponent& name) {
        name.active = true;
        name.name = "Main Light";
        });

    Entity lightEntity2 = ecsmanager.createEntity();
    ecsmanager.addComponent<LightComponent>(lightEntity2);
    ecsmanager.editComponent<LightComponent>(lightEntity2, [](LightComponent& light) {
        light.type = LightType::Spot;
        light.color = glm::vec3(1.0f, 0.0f, 0.0f);
        light.direction = glm::vec3(-1.0f, -1.0f, 0.0f);
        light.intensity = 1.0f;
        light.farPlane = 25.0f;
        light.nearPlane = 1.0f;
        light.cutoff = glm::cos(glm::radians(60.0f));
        light.outerCutoff = glm::cos(glm::radians(0.0f));
        light.radius = 20.0f;
        });

    ecsmanager.addComponent<TransformComponent>(lightEntity2);
    ecsmanager.editComponent<TransformComponent>(lightEntity2, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(-17.6f, -3.4f, 54.0f);
        });

    ecsmanager.editComponent<NameComponent>(lightEntity2, [](NameComponent& name) {
        name.active = true;
        name.name = "Spot Light";
        });

    Entity lightEntity3 = ecsmanager.createEntity();
    ecsmanager.addComponent<LightComponent>(lightEntity3);
    ecsmanager.editComponent<LightComponent>(lightEntity3, [](LightComponent& light) {
        light.type = LightType::Spot;
        light.color = glm::vec3(0.1725f, 0.7137f, 0.7608f);
        light.direction = glm::vec3(0.0f, -1.0f, -1.0f);
        light.intensity = 1.0f;
        light.farPlane = 25.0f;
        light.nearPlane = 1.0f;
        light.cutoff = glm::cos(glm::radians(60.0f));
        light.outerCutoff = glm::cos(glm::radians(0.0f));
        light.radius = 13.4f;
        });

    ecsmanager.addComponent<TransformComponent>(lightEntity3);
    ecsmanager.editComponent<TransformComponent>(lightEntity3, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(-22.1f, -2.2f, 58.9f);
        });

    ecsmanager.editComponent<NameComponent>(lightEntity3, [](NameComponent& name) {
        name.active = true;
        name.name = "Spot Light 2";
        });


    Entity volcanolight = ecsmanager.createEntity();
    ecsmanager.addComponent<LightComponent>(volcanolight);
    ecsmanager.editComponent<LightComponent>(volcanolight, [](LightComponent& light) {
        light.type = LightType::Point;
        light.color = glm::vec3(1.0f, 0.0f, 0.0f);
        light.direction = glm::vec3(-1.0f, -1.0f, 0.0f);
        light.intensity = 10.0f;
        light.farPlane = 25.0f;
        light.nearPlane = -25.0f;
        light.cutoff = glm::cos(glm::radians(60.0f));
        light.outerCutoff = glm::cos(glm::radians(0.0f));
        light.radius = 40.0f;
        });

    ecsmanager.addComponent<TransformComponent>(volcanolight);
    ecsmanager.editComponent<TransformComponent>(volcanolight, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(-28.0f, 26.0f, -37.0f);
        });

    ecsmanager.editComponent<NameComponent>(volcanolight, [](NameComponent& name) {
        name.active = true;
        name.name = "volcano Light";
        });

    Entity ufolight = ecsmanager.createEntity();
    ecsmanager.addComponent<LightComponent>(ufolight);
    ecsmanager.editComponent<LightComponent>(ufolight, [](LightComponent& light) {
        light.type = LightType::Spot;
        light.color = glm::vec3(1.0f, 0.4f, 1.0f);
        light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
        light.intensity = 10.0f;
        light.farPlane = 25.0f;
        light.nearPlane = 1.0f;
        light.cutoff = glm::cos(glm::radians(60.0f));
        light.outerCutoff = glm::cos(glm::radians(45.0f));
        light.radius = 40.0f;
        });

    ecsmanager.addComponent<TransformComponent>(ufolight);
    ecsmanager.editComponent<TransformComponent>(ufolight, [](TransformComponent& tr) {
        tr.active = true;
        tr.position = glm::vec3(25.0f, 18.0f, -33.0f);
        });

    ecsmanager.editComponent<NameComponent>(ufolight, [](NameComponent& name) {
        name.active = true;
        name.name = "ufo Light";
        });



    // Cargar modelos
    auto dragonMesh = std::make_shared<Model>("../data/Models/Alduin/Alduin.obj", "dragon");
    auto cubeMesh = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
    auto volcanoMesh = std::make_shared<Model>("../data/Models/Volcano/Volcano.obj", "volcano");
    auto tableMesh = std::make_shared<Model>("../data/Models/Table/RageTable.obj", "table");
    auto mikuMesh = std::make_shared<Model>("../data/Models/Miku/plMikuV2.obj", "miku");
    auto pokeHouseMesh = std::make_shared<Model>("../data/Models/Pikachu/base_mdl.obj", "pokeHouse");
    auto ufoMesh = std::make_shared<Model>("../data/Models/UFO/probeufo.obj", "UFO");
    auto SphereMesh = std::make_shared<Model>("../data/Models/Portal/Weighted_Sphere.obj", "Sphere");

    ecsmanager.resources.push_back(dragonMesh);
    ecsmanager.resources.push_back(cubeMesh);
    ecsmanager.resources.push_back(volcanoMesh);
    ecsmanager.resources.push_back(tableMesh);
    ecsmanager.resources.push_back(mikuMesh);
    ecsmanager.resources.push_back(pokeHouseMesh);
    ecsmanager.resources.push_back(ufoMesh);
    ecsmanager.resources.push_back(SphereMesh);


    //ENTITIES
    Entity floorEntity = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(floorEntity);
    ecsmanager.editComponent<TransformComponent>(floorEntity, [](TransformComponent& transform) {
        transform.position = { 0.0f, -77.0f, 0.0f };
        transform.scale = { 150.0f,150.0f,150.0f };
        });
    ecsmanager.addComponent<RenderComponent>(floorEntity);
    ecsmanager.editComponent<RenderComponent>(floorEntity, [&](RenderComponent& modelComp) {
        modelComp.model = tableMesh;
        });
    ecsmanager.editComponent<NameComponent>(floorEntity, [](NameComponent& name) {
        name.name = "Floor";
        });

    // Crear algunos obstáculos/decoración estática
    Entity volcano = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(volcano);
    ecsmanager.editComponent<TransformComponent>(volcano, [](TransformComponent& transform) {
        transform.position = { -27.0f, -7.0f, -36.0f };
        transform.rotation = { 0.0f,-104.0f,0.0f };
        transform.scale = { 0.2f, 0.2f, 0.2f };
        });
    ecsmanager.addComponent<RenderComponent>(volcano);
    ecsmanager.editComponent<RenderComponent>(volcano, [&](RenderComponent& modelComp) {
        modelComp.model = volcanoMesh;
        });
    ecsmanager.editComponent<NameComponent>(volcano, [](NameComponent& name) {
        name.name = "volcano";
        });


    Entity miku = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(miku);
    ecsmanager.editComponent<TransformComponent>(miku, [](TransformComponent& transform) {
        transform.position = { -23.8f, -5.8f, 57.7f };
        transform.rotation = { 0.0f,472.0f,0.0f };
        transform.scale = { 1.0f, 1.0f, 1.0f };
        });
    ecsmanager.addComponent<RenderComponent>(miku);
    ecsmanager.editComponent<RenderComponent>(miku, [&](RenderComponent& modelComp) {
        modelComp.model = mikuMesh;
        });
    ecsmanager.editComponent<NameComponent>(miku, [](NameComponent& name) {
        name.name = "miku";
        });

    Entity pokehouse = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(pokehouse);
    ecsmanager.editComponent<TransformComponent>(pokehouse, [](TransformComponent& transform) {
        transform.position = { -39.8f, -6.0f, 61.6f };
        transform.rotation = { 0.0f,128.0f,0.0f };
        transform.scale = { 7.0f, 7.0f, 7.0f };
        });
    ecsmanager.addComponent<RenderComponent>(pokehouse);
    ecsmanager.editComponent<RenderComponent>(pokehouse, [&](RenderComponent& modelComp) {
        modelComp.model = pokeHouseMesh;
        });
    ecsmanager.editComponent<NameComponent>(pokehouse, [](NameComponent& name) {
        name.name = "pokeHouse";
        });


    Entity scriptedEntity = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(scriptedEntity);
    ecsmanager.editComponent<TransformComponent>(scriptedEntity, [](TransformComponent& transform) {
        transform.position = { -10.0f, 20.0f, -89.0f };
        transform.scale = { 0.001f,  0.001f,  0.001f };
        });
    ecsmanager.addComponent<RenderComponent>(scriptedEntity);
    ecsmanager.editComponent<RenderComponent>(scriptedEntity, [&](RenderComponent& modelComp) {
        modelComp.model = SphereMesh;
        });
    auto pyScript = std::make_shared<PythonScript>("../data/Scripts/animated_cube.py");
    ecsmanager.addComponent<ScriptComponent>(scriptedEntity);
    ecsmanager.editComponent<ScriptComponent>(scriptedEntity, [pyScript](ScriptComponent& script) {
        script.scriptPath = "../data/Scripts/animated_cube.py";
        script.enableHotReload = true;
        script.hotReloadCheckInterval = 1.0f;
        script.initialized = true;
        script.active = true;
        script.script = pyScript;
        });
    ecsmanager.editComponent<NameComponent>(scriptedEntity, [](NameComponent& name) {
        name.name = "Scripted Sphere";
        });

    Entity scriptedEntity2 = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(scriptedEntity2);
    ecsmanager.editComponent<TransformComponent>(scriptedEntity2, [](TransformComponent& transform) {
        transform.position = { -10.0f, 20.0f, -89.0f };
        transform.scale = { 0.001f,  0.001f,  0.001f };
        });
    ecsmanager.addComponent<RenderComponent>(scriptedEntity2);
    ecsmanager.editComponent<RenderComponent>(scriptedEntity2, [&](RenderComponent& modelComp) {
        modelComp.model = SphereMesh;
        });
    auto pyScript2 = std::make_shared<PythonScript>("../data/Scripts/animated_cube2.py");
    ecsmanager.addComponent<ScriptComponent>(scriptedEntity2);
    ecsmanager.editComponent<ScriptComponent>(scriptedEntity2, [pyScript2](ScriptComponent& script) {
        script.scriptPath = "../data/Scripts/animated_cube2.py";
        script.enableHotReload = true;
        script.hotReloadCheckInterval = 1.0f;
        script.initialized = true;
        script.active = true;
        script.script = pyScript2;
        });
    ecsmanager.editComponent<NameComponent>(scriptedEntity2, [](NameComponent& name) {
        name.name = "Scripted Sphere 2";
        });

    Entity scriptedEntity3 = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(scriptedEntity3);
    ecsmanager.editComponent<TransformComponent>(scriptedEntity3, [](TransformComponent& transform) {
        transform.position = { -10.0f, 20.0f, -89.0f };
        transform.scale = { 0.001f,  0.001f,  0.001f };
        });
    ecsmanager.addComponent<RenderComponent>(scriptedEntity3);
    ecsmanager.editComponent<RenderComponent>(scriptedEntity3, [&](RenderComponent& modelComp) {
        modelComp.model = SphereMesh;
        });
    auto pyScript3 = std::make_shared<PythonScript>("../data/Scripts/animated_cube3.py");
    ecsmanager.addComponent<ScriptComponent>(scriptedEntity3);
    ecsmanager.editComponent<ScriptComponent>(scriptedEntity3, [pyScript3](ScriptComponent& script) {
        script.scriptPath = "../data/Scripts/animated_cube3.py";
        script.enableHotReload = true;
        script.hotReloadCheckInterval = 1.0f;
        script.initialized = true;
        script.active = true;
        script.script = pyScript3;
        });
    ecsmanager.editComponent<NameComponent>(scriptedEntity3, [](NameComponent& name) {
        name.name = "Scripted Sphere 3";
        });


    Entity ufo = ecsmanager.createEntity();
    ecsmanager.addComponent<TransformComponent>(ufo);
    ecsmanager.editComponent<TransformComponent>(ufo, [](TransformComponent& transform) {
        transform.position = { 25.0f, 20.0f, -34.0f };
        transform.scale = { 3.5f ,3.5f , 3.5f };
        });
    ecsmanager.addComponent<RenderComponent>(ufo);
    ecsmanager.editComponent<RenderComponent>(ufo, [&](RenderComponent& modelComp) {
        modelComp.model = ufoMesh;
        });
    ecsmanager.editComponent<NameComponent>(ufo, [](NameComponent& name) {
        name.name = "UFO";
        });




    // Inicializar ImGui
    LuquiImgui imgui(&window.value());

    // Variables para el deltaTime
    float deltaTime = 0.0f;
    float lastFrameTime = 0.0f;

    // Variables de control del jugador
    float playerSpeed = 5.0f; // Velocidad de movimiento
    float rotationSpeed = 90.0f; // Velocidad de rotación en grados por segundo

    // Ciclo del juego
    while (!window->isOpen()) {
        // Calcular deltaTime
        float currentTime = (float)glfwGetTime();
        deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;

        imgui.NewFrame();

        // Actualizar otras transformaciones (rotación automática para decoraciones)
        for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
            if (!ecsmanager.isEntityAlive(entity)) continue;

            auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
            if (transformOpt && transformOpt.value()->active) {
                // Solo aplicar rotación automática a los obstáculos (no al cubo con script)
                auto nameOpt = ecsmanager.getComponent<NameComponent>(entity);
                if (nameOpt && nameOpt.value()->name.find("Obstacle") != std::string::npos) {
                    float rotation = glm::radians(currentTime * 50.0f); // Rotación más lenta
                    transformOpt.value()->rotation.y = rotation;
                }
                RenderSystem::UpdateTransformMatrix(*transformOpt.value());
            }
        }

        // *** ACTUALIZAR SISTEMA DE SCRIPTS ***
        scriptSystem.update(ecsmanager, deltaTime);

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

        // Renderizar la escena usando deferred rendering
        deferredRenderer.GeometryPass(ecsmanager, gBufferProgram, view, projection);
        deferredRenderer.ShadowPass(ecsmanager, shadowProgram, pointShadowProgram, lightingProgram, CameraEntity);
        glViewport(0, 0, LUQUI_Window_Width, LUQUI_Window_Height);
        deferredRenderer.LightingPass(ecsmanager, lightingProgram, CameraEntity);
        deferredRenderer.FinalPass(lightingProgram);
        deferredRenderer.SkyBoxPass(skybox, SkyBoxProgram, view, projection);

        imgui.EntityWindows(ecsmanager);
        imgui.Render();
        window->render();
    }

    // Limpiar sistema de scripts antes de salir
    scriptSystem.shutdown();

    window->~Window();
    WS->~WindowSystem();
    return 0;
}