#pragma once
#include <glad/glad.h> // include glad to get all the required OpenGL headers
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Vector3Constants
{
public:
    inline static const glm::vec3 Up{0.0f, 1.0f, 0.0f};
    inline static const glm::vec3 Down{0.0f, -1.0f, 0.0f};
    inline static const glm::vec3 HorizontalAABBSize{1.0f, 0.0f, 1.0f};
};

extern const unsigned int SCR_WIDTH;
extern const unsigned int SCR_HEIGHT;
extern float windowAspect;
extern int framebufferWidth;
extern int framebufferHeight;
extern glm::vec3 lightPos;