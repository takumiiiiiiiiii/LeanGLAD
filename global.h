#pragma once
#include <glad/glad.h> // include glad to get all the required OpenGL headers
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

extern const unsigned int SCR_WIDTH;
extern const unsigned int SCR_HEIGHT;
extern float windowAspect;
extern int framebufferWidth;
extern int framebufferHeight;
extern glm::vec3 lightPos;