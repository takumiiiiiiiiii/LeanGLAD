#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "../Entity/Object.h"
#include "../Collision/CollisionMesh.h"
#include "Cube.h"
#include "CubeBehavior.h"

class DefaultCubeBehavior : public CubeBehavior
{
public:
    void Update(
        Cube& cube,
        float deltaTime
    ) override;
};