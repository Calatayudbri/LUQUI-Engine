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

float deltaTime = 0.0f; // Tiempo entre frames
float lastFrameTime = 0.0f; // Tiempo del frame anterior

// -----------------------------------------
unsigned int quadVAO = 0;
unsigned int quadVBO;

void message_callback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, GLchar const* message, void const* user_param)
{
	auto const src_str = [source]() {
		switch (source)
		{
		case GL_DEBUG_SOURCE_API: return "API";
		case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "WINDOW SYSTEM";
		case GL_DEBUG_SOURCE_SHADER_COMPILER: return "SHADER COMPILER";
		case GL_DEBUG_SOURCE_THIRD_PARTY: return "THIRD PARTY";
		case GL_DEBUG_SOURCE_APPLICATION: return "APPLICATION";
		case GL_DEBUG_SOURCE_OTHER: return "OTHER";
		}
		}();

	auto const type_str = [type]() {
		switch (type)
		{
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

void renderQuad()
{
	if (quadVAO == 0)
	{
		float quadVertices[] = {
			// positions        // texture Coords
			-1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
			-1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
			 1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
			 1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
		};
		// setup plane VAO
		glGenVertexArrays(1, &quadVAO);
		glGenBuffers(1, &quadVBO);
		glBindVertexArray(quadVAO);
		glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	}
	glBindVertexArray(quadVAO);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
}


int main() {
	auto ws = WindowSystem::make();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	auto window = Window::make(LUQUI_Window_Width, LUQUI_Window_Height, "LUQUI");
	if (nullptr == window->window) {
		return -1;
	}
	srand((unsigned int)time(NULL));
	window->setCurrentWindowActive();
	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback(message_callback, nullptr);
	glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
	// Declaramos un gestor de input asociado a la ventana en activo.
	Input input(window->window);

	/** Creating shaders */
	Shader shadow_vertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/shadow_vertex.vs");

	Shader shadow_fragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/shadow_fragment.fs");

	Shader vertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/vertex.vs");

	Shader fragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/fragment.fs");

	Shader quad_vertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/debug_shader_vertex.vs");

	Shader quad_fragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/debug_shader_fragment.fs");

	/** Creating Program */
	Program program = Program(&vertex, &fragment);

	Program shadow_program = Program(&shadow_vertex, &shadow_fragment);

	// Cargar los shaders de point shadows
	Shader pointShadowVertex = Shader(Shader::ShaderType::kShaderType_Vertex, "../data/Shaders/point_shadow_vertex.vs");

	Shader pointShadowGeometry = Shader(Shader::ShaderType::kShaderType_Geometry, "../data/Shaders/point_shadow_geometry.gs");

	Shader pointShadowFragment = Shader(Shader::ShaderType::kShaderType_Fragment, "../data/Shaders/point_shadow_fragment.fs");

	// Crear programa para point shadows
	Program pointShadowProgram = Program(&pointShadowVertex, &pointShadowFragment, &pointShadowGeometry);


	/** Creating Program */
	Program quad_program = Program(&quad_vertex, &quad_fragment);

	///////END OF PROGRAM & SHADERS/////

	// Creamos un gestor de entidades
	ECSManager ecsmanager;

	// Declaramos los sistemas que se utilizar�n en el programa.
	RenderSystem renderSystem;
	InputSystem inputSystem;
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
		camera.position = glm::vec3(0.0f, 0.0f, 0.0f); // Nueva posición
		camera.updateViewMatrix(); // Actualizar la matriz de vista
		camera.updateProjectionMatrix();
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

	//Crear una entidad para la luz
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

	Entity spotlightEntity2 = ecsmanager.createEntity();

	ecsmanager.editComponent<LightComponent>(spotlightEntity2, [](LightComponent& light) {
		light.type = LightType::Spot; // Tipo de luz (Spotlight)
		light.color = glm::vec3(1.0f, 0.0f, 1.0f); // Color de la luz (blanco)
		light.direction = glm::vec3(0.0f, -1.0f, 0.0f); // Dirección de la luz
		light.intensity = 2.0f; // Intensidad de la luz
		light.farPlane = 25.0f;
		light.nearPlane = 1.0f;
		light.cutoff = glm::cos(glm::radians(12.5f)); // Ángulo de corte interior (12.5 grados)
		light.outerCutoff = glm::cos(glm::radians(17.5f)); // Ángulo de corte exterior (17.5 grados)
		light.radius = 25.0f;
		});

	ecsmanager.editComponent<TransformComponent>(spotlightEntity2, [](TransformComponent& tr) {
		tr.active = true;
		tr.position = glm::vec3(0.0f, 10.0f, 10.0f);

		});


	Entity spotlightEntity21 = ecsmanager.createEntity();

	ecsmanager.editComponent<LightComponent>(spotlightEntity21, [](LightComponent& light) {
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

	ecsmanager.editComponent<TransformComponent>(spotlightEntity21, [](TransformComponent& tr) {
		tr.active = true;
		tr.position = glm::vec3(10.0f, 10.0f, 0.0f);

		});

	auto mesh = std::make_shared<Model>("../data/Models/Alduin/Alduin.obj", "dragon");
	auto cube_mesh = std::make_shared<Model>("../data/Models/cube/cube.obj", "cube");
	ecsmanager.resources.push_back(mesh);
	ecsmanager.resources.push_back(cube_mesh);

	//// Crear la primera entidad para el modelo 1
	Entity modelEntity1 = ecsmanager.createEntity();

	ecsmanager.editComponent<TransformComponent>(modelEntity1, [](TransformComponent& transform) {
		transform.position = { 0.0f, 0.0f, 0.0f }; // Posición del primer modelo
		transform.scale = { 0.01f, 0.01f, 0.01f };
		});

	ecsmanager.editComponent<RenderComponent>(modelEntity1, [&](RenderComponent& modelComp) {
		modelComp.model = mesh; // Cargar el primer modelo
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
	
	//load script
	std::shared_ptr<PythonScript> s = std::make_shared<PythonScript>("../data/Scripts/rotate_object.py");
	ecsmanager.scripts.push_back(s);

	//////////////////////////////////
	//program.CreateShadowMap();
	//program.CreateCubeShadowMap();
	LuquiImgui LuquiImgui(&window.value());

	// Ciclo del juego
	while (!window->isOpen()) {

		LuquiImgui.NewFrame();

		float currentFrameTime = glfwGetTime();

		// Calcular el delta time
		deltaTime = currentFrameTime - lastFrameTime;

		// Actualizar el tiempo del frame anterior
		lastFrameTime = currentFrameTime;
		scriptSystem.update(ecsmanager, deltaTime);
		//float rotation = glm::radians((float)glfwGetTime() * 100.0f);
		//glEnable(GL_COLOR_BUFFER_BIT);
		for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity)
		{
			if (auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity))
			{
				//transformOpt.value()->rotation.y = rotation;
				RenderSystem::UpdateTransformMatrix(*transformOpt.value());
			}
		}
		// Limpiar la pantalla
		glClearColor(0.4, 0.4, 0.4, 1.0);
		glFrontFace(GL_CCW);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		/*glDepthMask(GL_TRUE);*/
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

		glm::mat4 lightProjection = glm::mat4(1.0f), lightView = glm::mat4(1.0f), lightSpaceMatrix = glm::mat4(1.0f);

		auto cameraComponent = ecsmanager.getComponent<CameraComponent>(CameraEntity);
		// Gestion de camara
		auto inputCameraComponentOpt = ecsmanager.getComponent<InputComponent>(CameraEntity);
		if (cameraComponent) {
			glm::vec3 cameraPosition = cameraComponent.value()->position;

			if (inputCameraComponentOpt)
				inputSystem.updateFlyCam(inputCameraComponentOpt.value(), cameraComponent.value(), input, deltaTime);
			// Usa las matrices de la cámara del componente
			cameraComponent.value()->updateViewMatrix();
			cameraComponent.value()->updateProjectionMatrix();
			view = cameraComponent.value()->view;
			projection = cameraComponent.value()->projection;
			program.setVec3("cameraPos", cameraPosition);

			printf("%f | %f | %f \n", cameraComponent.value()->position.x, cameraComponent.value()->position.y, cameraComponent.value()->position.z);
		}
		auto camera = ecsmanager.getComponent<CameraComponent>(CameraEntity).value();
		// Pasar las matrices de vista y proyección al shader
		if (camera) {

			program.setmat4("view", view);

			program.setmat4("projection", projection);
		}

		for (Entity Light_entity = 1; Light_entity < ecsmanager.get_nextEntity(); ++Light_entity)
		{
			// Configurar la luz en el shader
			auto lightOpt = ecsmanager.getComponent<LightComponent>(Light_entity);
			auto lightTransformOpt = ecsmanager.getComponent<TransformComponent>(Light_entity);
			if (!ecsmanager.isEntityAlive(Light_entity)) continue;
			if (!lightOpt.has_value()) continue;
			program.use();
			/*glActiveTexture(GL_TEXTURE10);
			glBindTexture(GL_TEXTURE_2D, lightOpt.value()->depthMap);
			program.unuse();*/

			renderSystem.RenderShadowPass(ecsmanager, shadow_program, pointShadowProgram, program, CameraEntity, Light_entity, lightProjection, lightView, lightSpaceMatrix);

			glViewport(0, 0, LUQUI_Window_Width, LUQUI_Window_Height);

			renderSystem.SetupLightProperties(program, *lightOpt.value(), lightSpaceMatrix, *lightTransformOpt.value());

			renderSystem.RenderScene(ecsmanager, program, model, view, projection);
			glBlendFunc(GL_ONE, GL_ONE);
			/*glDepthMask(GL_FALSE);*/
		}
		/*	glDepthMask(GL_TRUE);*/
		glDepthFunc(GL_LESS);
		glDisable(GL_BLEND);


		// render Depth map to quad for visual debugging
  // ---------------------------------------------
		//renderSystem.RenderDebugQuad(quad_program, program.get_depthMap());

		// Intercambiar buffers
		LuquiImgui.Render();
		window->render();
	}

	window->~Window();
	ws->~WindowSystem();
	return 0;
}
