#include "CubeGroup.h"
#include "../Shader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <stdexcept>

Cube& CubeGroup::AddCube(
    std::unique_ptr<Cube> cube,
    glm::ivec3 gridPosition
)
{
    if (!cube)
    {
        throw std::invalid_argument("CubeGroup::AddCube: cube must not be null");
    }

    Cube& cubeReference = *cube;
    glm::vec3 localScale = cubeReference.GetScale();

    cubes.push_back(CubePart{
        std::move(cube),
        gridPosition,
        localScale
    });

    UpdateAdjacency();
    return cubeReference;
}

void CubeGroup::RemoveCube(uint32_t cubeId)
{
    for (auto it = cubes.begin(); it != cubes.end(); ++it)
    {
        if (it->cube && it->cube->GetCubeId() == cubeId)
        {
            cubes.erase(it);
            UpdateAdjacency();
            return;
        }
    }
}

void CubeGroup::Update(float deltaTime)
{
    UpdateAdjacency();

    for (auto& cubePart : cubes)
    {
        if (cubePart.cube)
        {
            cubePart.cube->Update(deltaTime);
        }
    }
}

void CubeGroup::Draw(Shader& shader)
{
    UpdateAdjacency();

    for (auto& cubePart : cubes)
    {
        if (cubePart.cube)
        {
            cubePart.cube->Draw(shader);
        }
    }
}

void CubeGroup::SetPosition(glm::vec3 position)
{
    transform.SetPosition(position);
    UpdateAdjacency();
}

void CubeGroup::SetRotation(glm::quat rotation)
{
    rotation = glm::normalize(rotation);
    transform.SetRotation(glm::degrees(glm::eulerAngles(rotation)));
    UpdateAdjacency();
}

void CubeGroup::SetScale(glm::vec3 scale)
{
    transform.SetScale(scale);
    UpdateAdjacency();
}

void CubeGroup::registerCollision(CollisionMesh& collision){
    for (const auto& cubePart : cubes) {
        if (cubePart.cube) {
            // std::cout << cubePart.cube->GetScale().x;
            // std::cout << cubePart.cube->GetScale().y;
            // std::cout << cubePart.cube->GetScale().z << std::endl;
            cubePart.cube->RegisterCollisionAndStoreIndices(collision);
        }
    }
}

void CubeGroup::UpdateAdjacency()
{
    const glm::mat4 groupModel = GetModelMatrix();
    const glm::vec3 groupScale = transform.GetScale();
    const glm::vec3 groupRotation = transform.GetRotation();
    //親のTransformを子のCubeに適用
    for (auto& cubePart : cubes)
    {
        if (!cubePart.cube)
        {
            continue;
        }

        const glm::vec3 gridPosition = glm::vec3(cubePart.gridPosition);
        const glm::vec3 worldPosition = glm::vec3(
            groupModel * glm::vec4(gridPosition, 1.0f)
        );

        cubePart.cube->SetTransformPosition(worldPosition);
        cubePart.cube->SetScale(groupScale * cubePart.localScale);
        cubePart.cube->GetTransform().SetRotation(groupRotation);
    }
}

glm::mat4 CubeGroup::GetModelMatrix() const
{
    return transform.GetModelMatrix();
}

