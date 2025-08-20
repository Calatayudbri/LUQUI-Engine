#include "DeferredRenderer.hpp"
#include "imgui.h"
#include "Imgui.hpp"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/ext/matrix_transform.hpp>

DeferredRenderer::DeferredRenderer(unsigned int windowWidth, unsigned int windowHeight)
{
	width = windowWidth;
	height = windowHeight;

	SetupGBuffer();
	SetupQuad();
}

void DeferredRenderer::SetupGBuffer()
{
	// Create G-Buffer
	glCreateFramebuffers(1, &gBuffer);

	// Position buffer
	glCreateTextures(GL_TEXTURE_2D, 1, &gPosition);
	glTextureStorage2D(gPosition, 1, GL_RGBA16F, width, height);
	glTextureParameteri(gPosition, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(gPosition, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureParameteri(gPosition, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gPosition, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glNamedFramebufferTexture(gBuffer, GL_COLOR_ATTACHMENT0, gPosition, 0);

	// Normal buffer
	glCreateTextures(GL_TEXTURE_2D, 1, &gNormal);
	glTextureStorage2D(gNormal, 1, GL_RGBA16F, width, height);
	glTextureParameteri(gNormal, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(gNormal, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureParameteri(gNormal, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gNormal, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glNamedFramebufferTexture(gBuffer, GL_COLOR_ATTACHMENT1, gNormal, 0);

	// Albedo buffer (color)
	glCreateTextures(GL_TEXTURE_2D, 1, &gAlbedoSpec);
	glTextureStorage2D(gAlbedoSpec, 1, GL_RGBA16F, width, height);
	glTextureParameteri(gAlbedoSpec, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(gAlbedoSpec, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureParameteri(gAlbedoSpec, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gAlbedoSpec, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glNamedFramebufferTexture(gBuffer, GL_COLOR_ATTACHMENT2, gAlbedoSpec, 0);

	// Specular buffer
 /*   glCreateTextures(GL_TEXTURE_2D, 1, &gSpecular);
	glTextureStorage2D(gSpecular, 1, GL_RGBA8, width, height);
	glTextureParameteri(gSpecular, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(gSpecular, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureParameteri(gSpecular, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gSpecular, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glNamedFramebufferTexture(gBuffer, GL_COLOR_ATTACHMENT3, gSpecular, 0);*/

	// Tell OpenGL which color attachments we'll use (of this framebuffer) for rendering
	GLuint attachments[3] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2 };

	glNamedFramebufferDrawBuffers(gBuffer, 3, attachments);

	// Create and attach depth renderbuffer
	glCreateRenderbuffers(1, &rboDepth);
	glNamedRenderbufferStorage(rboDepth, GL_DEPTH_COMPONENT, width, height);
	glNamedFramebufferRenderbuffer(gBuffer, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rboDepth);

	// Check if framebuffer is complete
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "Framebuffer not complete!" << std::endl;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DeferredRenderer::SetupQuad()
{
	float quadVertices[] = {
		// posiciones         // texcoords
		-1.0f,  1.0f, 0.0f,   0.0f, 1.0f,
		-1.0f, -1.0f, 0.0f,   0.0f, 0.0f,
		 1.0f,  1.0f, 0.0f,   1.0f, 1.0f,
		 1.0f, -1.0f, 0.0f,   1.0f, 0.0f,
	};

	// setup quad VAO
	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);
	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);
}

void DeferredRenderer::ShadowPass(ECSManager& ecsmanager, Program& shadowProgram, Program& pointShadowProgram, Program& lightingProgram, Entity& CameraEntity)
{
	RenderSystem renderSystem;

	// Renderizar sombras para cada luz
	for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
		if (!ecsmanager.isEntityAlive(entity)) continue;

		auto light = ecsmanager.getComponent<LightComponent>(entity);
		if (!light.has_value()) continue;
		if (light && light.value()->active) {

			renderSystem.RenderShadowPass(ecsmanager, shadowProgram, pointShadowProgram,
				lightingProgram, CameraEntity, entity,
				lightProjection, lightView, lightSpaceMatrix);
		}
	}
}

void DeferredRenderer::GeometryPass(ECSManager& ecsmanager, Program& gBufferProgram, glm::mat4& view, glm::mat4& projection)
{
	glViewport(0, 0, LUQUI_Window_Width, LUQUI_Window_Height);
	glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gBufferProgram.use();

	gBufferProgram.setmat4("view", view);
	gBufferProgram.setmat4("projection", projection);

	for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
		if (!ecsmanager.isEntityAlive(entity)) continue;

		if (ecsmanager.getComponent<LightComponent>(entity).has_value()) continue;

		auto transformOpt = ecsmanager.getComponent<TransformComponent>(entity);
		auto renderOpt = ecsmanager.getComponent<RenderComponent>(entity);

		if (transformOpt && renderOpt && renderOpt.value()->active && renderOpt.value()->model) {

			gBufferProgram.setmat4("model", transformOpt.value()->transform_matrix);

			renderOpt.value()->model->Draw(gBufferProgram);
		}
	}

	// Unbind G-Buffer
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DeferredRenderer::SkyBoxPass(Skybox& skybox, Program& skyboxProgram, glm::mat4& view, glm::mat4& projection)
{
	skybox.Draw(skyboxProgram,view,projection);
}

void DeferredRenderer::LightingPass(ECSManager& ecsmanager, Program& lightProgram, Entity cameraEntity)
{
	auto camera = ecsmanager.getComponent<CameraComponent>(cameraEntity);
	if (!camera || !camera.value()->active) return;

	glClear(/*GL_COLOR_BUFFER_BIT |*/ GL_DEPTH_BUFFER_BIT);
	lightProgram.use();
	glBindTextureUnit(0, gPosition);
	/*lightProgram.setInt("gPosition",0);*/
	glBindTextureUnit(1, gNormal);
	//lightProgram.setInt("gNormal", 1);
	glBindTextureUnit(2, gAlbedoSpec);
	//lightProgram.setInt("gAlbedoSpec", 2);
  /*  glBindTextureUnit(3, gSpecular);
	lightProgram.setInt("gSpecular", 3);*/

	lightProgram.setVec3("viewPos", camera.value()->position);

	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE);
	glBlendEquation(GL_FUNC_ADD);
	glDepthFunc(GL_LEQUAL);
	for (Entity entity = 1; entity < ecsmanager.get_nextEntity(); ++entity) {
		if (!ecsmanager.isEntityAlive(entity)) continue;

		auto light = ecsmanager.getComponent<LightComponent>(entity);
		auto light_tr = ecsmanager.getComponent<TransformComponent>(entity);
		if (light && light.value()->active) {
			std::string lightPrefix = "lights.";

			lightProgram.setInt(lightPrefix + "type", static_cast<int>(light.value()->type));
			lightProgram.setVec3(lightPrefix + "color", light.value()->color);
			lightProgram.setFloat(lightPrefix + "intensity", light.value()->intensity);

			switch (light.value()->type) {
			case LightType::Directional:
				lightProgram.setVec3(lightPrefix + "direction", light.value()->direction);
				break;

			case LightType::Point:
				lightProgram.setVec3(lightPrefix + "position", light_tr.value()->position);
				lightProgram.setFloat(lightPrefix + "radius", light.value()->radius);

				// Vincular shadow cubemap
			   /* glActiveTexture(GL_TEXTURE4 + lightIndex);
				glBindTexture(GL_TEXTURE_CUBE_MAP, light.value()->cubeDepthMap);*/
				glBindTextureUnit(11, light.value()->cubeDepthMap);
				//lightProgram.setInt(lightPrefix + "shadowCubemap", 4 + lightIndex);
				lightProgram.setFloat("far_plane", light.value()->farPlane);
				break;

			case LightType::Spot:
				lightProgram.setVec3(lightPrefix + "position", light_tr.value()->position);
				lightProgram.setVec3(lightPrefix + "direction", light.value()->direction);
				lightProgram.setFloat(lightPrefix + "cutoff", light.value()->cutoff);
				lightProgram.setFloat(lightPrefix + "outerCutoff", light.value()->outerCutoff);
				lightProgram.setFloat(lightPrefix + "radius", light.value()->radius);
				break;
			}

			if (light.value()->type != LightType::Point) {
				/* glActiveTexture(GL_TEXTURE20 + lightIndex);
				 glBindTexture(GL_TEXTURE_2D, light.value()->depthMap);*/
				glBindTextureUnit(10, light.value()->depthMap);
				//lightProgram.setInt(lightPrefix + "shadowMap", 20 + lightIndex);

				lightSpaceMatrix = CalculateLightSpaceMatrix(*light.value(),*light_tr.value(), camera.value()->position, camera.value()->front,camera.value()->up);
				lightProgram.setmat4(lightPrefix + "lightSpaceMatrix", lightSpaceMatrix);
			}


			// Render quad
			glBindVertexArray(quadVAO);
			glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
			glBindVertexArray(0);
		}
	}
	glDisable(GL_BLEND);
	glDepthFunc(GL_LESS);

	lightProgram.unuse();

}

void DeferredRenderer::FinalPass(Program& finalProgram)
{
	/* glBindFramebuffer(GL_FRAMEBUFFER, 0);

	 glClearColor(0.4f, 0.4f, 0.4f, 1.0f);
	 glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);


	 finalProgram.use();


	 glBindTextureUnit(0, gAlbedo);
	 finalProgram.setInt("gAlbedo", 0);


	 glBindVertexArray(quadVAO);
	 glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	 glBindVertexArray(0);

	 finalProgram.unuse();*/

	glBindFramebuffer(GL_READ_FRAMEBUFFER, gBuffer);

	//use defautl framebuffer
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

	glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);


	ImGui::Begin("Debug Textures View");
	LuquiImgui::RenderImageCentered((ImTextureID)LuquiImgui::convertImageToImGuiFormat(gPosition), 256, 256);
	LuquiImgui::RenderImageCentered((ImTextureID)LuquiImgui::convertImageToImGuiFormat(gNormal), 256, 256);
	LuquiImgui::RenderImageCentered((ImTextureID)LuquiImgui::convertImageToImGuiFormat(gAlbedoSpec), 256, 256);
	//LuquiImgui::RenderImageCentered((ImTextureID)LuquiImgui::convertImageToImGuiFormat(gSpecular), 256, 256);
	ImGui::End();

}

glm::mat4 DeferredRenderer::CalculateLightSpaceMatrix(const LightComponent& light, const TransformComponent& light_tr, const glm::vec3& cameraPos, const glm::vec3& cameraFront,const glm::vec3 cameraUp)
{

	switch (light.type) {
	case LightType::Directional: {
		glm::vec3 camera_target = cameraPos + cameraFront * 10.0f;
		lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f,
			light.nearPlane, light.farPlane);
		lightView = glm::lookAt(camera_target - light.direction,
			camera_target, cameraUp);
		break;
	}
	case LightType::Spot: {
		lightProjection = glm::perspective(glm::radians(light.fov), 1.0f, light.nearPlane, light.farPlane);
		lightView = glm::lookAt(light_tr.position - light.direction, light_tr.position , glm::vec3(0.0f, 0.0f, 1.0f));
		break;
	}

	case LightType::Point: {
		glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, light.farPlane);
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(-1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(0.0, 1.0, 0.0), glm::vec3(0.0, 0.0, 1.0)));
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(0.0, -1.0, 0.0), glm::vec3(0.0, 0.0, -1.0)));
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(0.0, 0.0, 1.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(shadowProj *
			glm::lookAt(light_tr.position, light_tr.position + glm::vec3(0.0, 0.0, -1.0), glm::vec3(0.0, -1.0, 0.0)));
		break;
	}
	default:
		break;
	}

	return lightProjection * lightView;
}

