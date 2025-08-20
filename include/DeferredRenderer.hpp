#ifndef __DEFERRED_RENDERER__
#define __DEFERRED_RENDERER__ 1

#include <GL/glew.h>
#include "glm/glm.hpp"
#include "Program.hpp"
#include "ECS/ECSManager.hpp"
#include "ECS/System.hpp"
#include "SkyBox.hpp"


class DeferredRenderer {

public:

    DeferredRenderer(unsigned int windowWidth, unsigned int windowHeight);

    ~DeferredRenderer() = default;

    void ShadowPass(ECSManager& ecsmanager, Program& shadowProgram, Program& pointShadowProgram, Program& lightingProgram, Entity& CameraEntity);

    void GeometryPass(ECSManager& ecsmanager, Program& gBufferProgram,
        glm::mat4& view, glm::mat4& projection);

    void SkyBoxPass(Skybox& skybox, Program& skyboxProgram, glm::mat4& view, glm::mat4& projection);

    void LightingPass(ECSManager& ecsmanager, Program& lightProgram, Entity cameraEntity);

    void FinalPass(Program& finalProgram);

protected:

    glm::mat4 CalculateLightSpaceMatrix(const LightComponent& light, const TransformComponent& light_tr, const glm::vec3& cameraPos, const glm::vec3& cameraFront, const glm::vec3 cameraUp);

private:
    
    unsigned int width;

    unsigned int height;
   
    GLuint gBuffer;   //g-buffer id

    GLuint gPosition; //Position texture for the G-buffer

    GLuint gNormal; //Normal texture for the G-buffer.

    GLuint gAlbedoSpec; //Albedo (color) texture for the G-buffer.

    //GLuint gSpecular; //Specular texture for the G-buffer

    GLuint rboDepth; //render buffer object

    // Quad for rendering
    GLuint quadVAO;
    GLuint quadVBO;

    glm::mat4 lightProjection = glm::mat4(1.0f), lightView = glm::mat4(1.0f), lightSpaceMatrix = glm::mat4(1.0f);
    std::vector<glm::mat4> shadowTransforms;
    void SetupQuad();


	void SetupGBuffer();


};


#endif