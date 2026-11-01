#include "global.h"

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT=1080;
float windowAspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
int framebufferWidth = static_cast<int>(SCR_WIDTH);
int framebufferHeight = static_cast<int>(SCR_HEIGHT);
glm::vec3 lightPos{2.0f, 3.0f, 2.0f};