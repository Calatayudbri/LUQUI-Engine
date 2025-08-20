#ifndef __SKY_BOX__
#define __SKY_BOX__ 1

#include <GL/glew.h>
#include <vector>
#include <string>
#include "Program.hpp"

class Skybox
{
public:
	Skybox(const std::vector<std::string>& faces);
	~Skybox();

	void Draw(Program& skyboxProgram, const glm::mat4& view, glm::mat4& projection);

private:
	unsigned int textureID;
	unsigned int VAO, VBO;

	void LoadCubemap(const std::vector<std::string>& faces);
	void SetupCube();
};


#endif // !__SKY_BOX__
